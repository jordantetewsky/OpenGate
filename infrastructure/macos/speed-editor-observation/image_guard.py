"""Validate retained code evidence and an exact on-disk arm64 Mach-O slice."""
import hashlib
import json
import pathlib
import struct


def configuration(path):
    value = json.loads(pathlib.Path(path).read_text())
    required = {"report-callback", "held-state-helper", "native-release",
                "device-destructor-a", "device-destructor-b", "device-destructor-c",
                "move-result3-slot", "roll-result3-slot", "audio-result3-slot", "shared-ui-update",
                "shared-ui-end", "family-cleanup", "owner-destructor", "ui-target-resolver"}
    if {item["name"] for item in value["guards"]} != required or len(value["guards"]) != len(required):
        raise ValueError("unexpected guard inventory")
    if value["selectedKeys"] != {"4": "CLOSE UP", "47": "SPLIT / MOVE", "44": "AUDIO LEVEL", "11": "ROLL"}:
        raise ValueError("unexpected selected controls")
    operations = value["operations"]
    if operations["maxOwners"] != 8:
        raise ValueError("invalid operation owner bound")
    if operations["ownerOffsets"] != {"transaction": 24, "page": 76, "operation": 80} or operations["detectorVptr"] != "0x11d4df648":
        raise ValueError("unverified operation fields")
    expected = {(47, 19, 15, 0x290, "move", "move-result3-slot"),
                (11, 3, 4, 0x280, "roll", "roll-result3-slot"),
                (44, 13, 11, 0x238, "audio-level", "audio-result3-slot")}
    actual = {(item["rawKey"], item["heldKind"], item["operationKind"], item["detectorOffset"], item["name"], item["beginGuard"])
              for item in operations["definitions"] if item["beginResult"] == 3}
    if actual != expected or len(operations["definitions"]) != 3:
        raise ValueError("unverified native operation mapping")
    limits = value["limits"]
    for field, maximum in {"durationMs": 900000, "records": 100000, "callbacks": 60000, "reportBytes": 128}.items():
        if type(limits[field]) is not int or not 1 <= limits[field] <= maximum:
            raise ValueError("invalid observer bound: " + field)
    for item in value["guards"]:
        data = bytes.fromhex(item["hex"])
        if not data or len(data) > 65536 or hashlib.sha256(data).hexdigest() != item["sha256"]:
            raise ValueError("invalid retained code guard: " + item["name"])
        if int(item["address"], 16) < int(value["preferredBase"], 16):
            raise ValueError("invalid preferred address")
    if len(bytes.fromhex(value["uuid"])) != 16 or len(bytes.fromhex(value["sha256"])) != 32:
        raise ValueError("invalid image identity")
    return value


def exact_read(stream, offset, size):
    stream.seek(offset)
    result = stream.read(size)
    if len(result) != size:
        raise ValueError("truncated image")
    return result


def arm64_slice(stream, file_size):
    header = exact_read(stream, 0, 8)
    magic, cpu = struct.unpack("<II", header)
    if magic == 0xFEEDFACF:
        if cpu != 0x100000C:
            raise ValueError("image is not arm64")
        return 0, file_size
    magic, count = struct.unpack(">II", header)
    if magic not in (0xCAFEBABE, 0xCAFEBABF) or not 1 <= count <= 64:
        raise ValueError("unsupported Mach-O container")
    stride = 32 if magic == 0xCAFEBABF else 20
    found = []
    for index in range(count):
        raw = exact_read(stream, 8 + index * stride, stride)
        cpu = struct.unpack_from(">I", raw)[0]
        offset, size = struct.unpack_from(">QQ" if stride == 32 else ">II", raw, 8)
        if not size or offset < 8 + count * stride or offset + size > file_size:
            raise ValueError("fat image slice out of bounds")
        if cpu == 0x100000C:
            found.append((offset, size))
    if len(found) != 1:
        raise ValueError("arm64 image selection is not unique")
    return found[0]


def verify_image(config, path=None):
    path = pathlib.Path(path or config["path"])
    with path.open("rb") as stream:
        file_size = path.stat().st_size
        start, size = arm64_slice(stream, file_size)
        digest = hashlib.sha256()
        stream.seek(start)
        remaining = size
        while remaining:
            chunk = stream.read(min(1024 * 1024, remaining))
            if not chunk:
                raise ValueError("truncated arm64 image")
            digest.update(chunk)
            remaining -= len(chunk)
        if digest.hexdigest() != config["sha256"]:
            raise ValueError("arm64 SHA-256 mismatch")
        header = exact_read(stream, start, 32)
        magic, cpu, _, _, count, command_size, _, _ = struct.unpack("<IIIIIIII", header)
        if magic != 0xFEEDFACF or cpu != 0x100000C or count > 256 or command_size > 65536 or 32 + command_size > size:
            raise ValueError("invalid arm64 Mach-O load commands")
        commands = exact_read(stream, start + 32, command_size)
        offset, uuid, segments = 0, None, []
        for _ in range(count):
            if offset + 8 > len(commands):
                raise ValueError("truncated load command")
            kind, length = struct.unpack_from("<II", commands, offset)
            if length < 8 or offset + length > len(commands):
                raise ValueError("load command outside bounds")
            if kind == 0x1B:
                if length != 24 or uuid is not None:
                    raise ValueError("invalid UUID command")
                uuid = commands[offset + 8:offset + 24].hex()
            if kind == 0x19:
                if length < 72:
                    raise ValueError("invalid segment command")
                vmaddr, vmsize, fileoff, filesize = struct.unpack_from("<QQQQ", commands, offset + 24)
                initprot = struct.unpack_from("<I", commands, offset + 60)[0]
                if fileoff + filesize > size:
                    raise ValueError("segment outside slice")
                segments.append((vmaddr, vmsize, fileoff, filesize, initprot))
            offset += length
        if uuid != config["uuid"]:
            raise ValueError("UUID mismatch")
        for guard in config["guards"]:
            address, expected = int(guard["address"], 16), bytes.fromhex(guard["hex"])
            matches = [(address - vmaddr + fileoff) for vmaddr, _, fileoff, filesize, protection in segments
                       if protection & 4 and vmaddr <= address and address + len(expected) <= vmaddr + filesize]
            if len(matches) != 1 or exact_read(stream, start + matches[0], len(expected)) != expected:
                raise ValueError("executable code guard mismatch: " + guard["name"])
    return {"path": str(path), "arm64SHA256": digest.hexdigest(), "sliceOffset": start,
            "sliceBytes": size, "uuid": uuid, "guardCount": len(config["guards"])}
