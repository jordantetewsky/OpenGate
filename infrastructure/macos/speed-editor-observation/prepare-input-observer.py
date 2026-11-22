#!/usr/bin/env python3
"""Prepare a guarded Frida source bundle; never attach, launch, or install."""
import argparse
import json
from pathlib import Path
import time
from image_guard import configuration, verify_image


def bundle(config):
    root = Path(__file__).resolve().parent
    return "'use strict';\nconst OBSERVER_CONFIG = " + json.dumps(config, separators=(",", ":")) + ";\n" + \
        (root / "observer-core.js").read_text() + "\n" + (root / "operation-observer.js").read_text() + "\n" + (root / "input-observer.js").read_text()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="Write the verified observer bundle to this file")
    parser.add_argument("--check-image", action="store_true", help="Verify exact installed arm64 image without writing a bundle")
    options = parser.parse_args()
    if not options.output and not options.check_image:
        parser.error("choose --output or --check-image; neither attaches to Resolve")
    config = configuration(Path(__file__).with_name("input-guards.json"))
    verified = verify_image(config)
    config["imageVerified"] = True
    config["verifiedAtEpochMs"] = int(time.time() * 1000)
    if options.output:
        options.output.parent.mkdir(parents=True, exist_ok=True)
        options.output.write_text(bundle(config))
        verified["preparedSource"] = str(options.output)
    print(json.dumps({"verified": verified, "attached": False, "limitations":
        "Full on-disk arm64 hash checked now; loaded UUID and selected code bytes are rechecked before listener installation."}, indent=2))


if __name__ == "__main__":
    main()
