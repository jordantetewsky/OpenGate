from pathlib import Path
import json
import subprocess
import sys
import tempfile
import unittest

GENERATOR = Path(__file__).resolve().parents[3] / "infrastructure/shared/build-workflow-commands.py"


class SwatchWorkflowChecks(unittest.TestCase):
    def test_workflow_target_survives_manager_rename(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            palette = root / "Colors.json"

            def save(*presets):
                palette.write_text(json.dumps({"schema": "com.cinewaltz.opengate.palette-design.v2",
                                               "presets": [{"id": key, "name": value} for key, value in presets]}))

            def build(stage, platform="macos", previous=None):
                output = root / stage
                command = [sys.executable, str(GENERATOR), "--platform", platform, "--output", str(output),
                           "--color-manager", "--swatch-palette", str(palette)]
                if previous:
                    command.extend(["--previous-swatch-manifest", str(previous)])
                result = subprocess.run(command, check=True, capture_output=True, text=True)
                self.assertIn("workflow command targets", result.stdout)
                manifest = output / "manifest.json"
                return output, manifest, {row["command"]: row for row in json.loads(manifest.read_text())
                                          if "swatch_name" in row}

            save(("indigo", "Indigo / Grain"), ("rose", "Rose"))
            before, manifest, first = build("before")
            save(("indigo", "Renamed Indigo"), ("mint", "Mint"))
            after, _, renamed = build("after", previous=manifest)
            key = "clip-color.timeline.preset.indigo"
            self.assertEqual(renamed[key]["file"], first[key]["file"])
            self.assertEqual(renamed[key]["swatch_name"], "Renamed Indigo")
            self.assertEqual((after / renamed[key]["file"]).read_bytes(),
                             (before / first[key]["file"]).read_bytes())
            self.assertNotIn("clip-color.timeline.preset.rose", renamed)
            retired_palette = json.loads(palette.read_text())
            retired_palette["removedSwatches"] = {"rose": {"name": "Rose", "fallback": "Pink"}}
            palette.write_text(json.dumps(retired_palette))
            retired, _, retired_rows = build("retired", previous=manifest)
            rose = "clip-color.timeline.preset.rose"
            self.assertEqual(retired_rows[rose]["file"], first[rose]["file"])
            self.assertEqual((retired / retired_rows[rose]["file"]).read_bytes(),
                             (before / first[rose]["file"]).read_bytes())
            windows, _, windows_rows = build("windows", "windows", manifest)
            self.assertIn("RegisterWindowMessageW", (windows / windows_rows[key]["file"]).read_text())


if __name__ == "__main__":
    unittest.main()
