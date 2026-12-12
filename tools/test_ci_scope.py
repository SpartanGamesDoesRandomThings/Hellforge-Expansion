import unittest
from pathlib import Path
from ci_scope import select, changed_paths

class ScopeTests(unittest.TestCase):
    def test_presentation(self):
        self.assertEqual(select(["native/src/dev_design.inc"]), dict(io=False, icons=False, stable=False))
    def test_icons(self):
        self.assertEqual(select(["native/src/pictures.inc"]), dict(io=False, icons=True, stable=True))
        self.assertTrue(select(["native/assets/icon.bin"])["icons"])
    def test_io(self):
        self.assertTrue(all(select(["native/src/json_windows.cpp"]).values()))
    def test_console(self):
        self.assertEqual(select(["native/src/console.cpp"]), dict(io=False, icons=False, stable=True))
    def test_unknown_and_full(self):
        for paths in (None, [], ["native/src/unknown.cpp"], ["native/sdk/hellforge_mod.h"], [".github/workflows/host-tests.yml"]):
            self.assertTrue(all(select(paths).values()))
        self.assertTrue(all(select(["native/src/dev_design.inc"], force=True).values()))
    def test_combined(self):
        self.assertEqual(select(["native/src/dev_design.inc", "native/assets/icon.bin"]), dict(io=False, icons=True, stable=False))
    def test_bad_base(self):
        self.assertIsNone(changed_paths("", "HEAD"))
        self.assertIsNone(changed_paths("0"*64, "HEAD"))

class ArtifactPolicyTests(unittest.TestCase):
    def test_main_candidate_uploads(self):
        workflow = (Path(__file__).resolve().parents[1] /
                    ".github/workflows/host-tests.yml").read_text(encoding="utf-8")
        self.assertIn("  push:\n    branches: [main, testing, armor-effect-profiles, research/armor-effect-readers]", workflow)
        expected = "        if: github.ref == 'refs/heads/main' && (github.event_name == 'push' || github.event_name == 'workflow_dispatch')"
        for name, path in (
            ("Upload public experimental candidate (not a release)", "ci-out/"),
            ("Upload development source and matching player build", "ci-development/"),
        ):
            with self.subTest(step=name):
                block = workflow.split("      - name: " + name + "\n", 1)[1].split("\n      - name:", 1)[0].split("\n  #", 1)[0]
                self.assertIn(expected, block.splitlines())
                self.assertIn("          path: " + path, block.splitlines())
                self.assertIn("          if-no-files-found: error", block.splitlines())
        self.assertIn("    needs: [host-tests, windows-native]", workflow)
        testing = workflow.split("      - name: Upload isolated testing candidate (not a release)\n", 1)[1].split("\n  #", 1)[0]
        self.assertIn("        if: (github.ref == 'refs/heads/testing' || github.ref == 'refs/heads/armor-effect-profiles' || github.ref == 'refs/heads/research/armor-effect-readers') && (github.event_name == 'push' || github.event_name == 'workflow_dispatch')", testing.splitlines())
        self.assertIn("          path: ci-out/", testing.splitlines())
        self.assertIn("          if-no-files-found: error", testing.splitlines())
        self.assertIn("name: HFE-testing-windows-", testing)
        self.assertIn("github.ref == 'refs/heads/armor-effect-profiles' || github.ref == 'refs/heads/research/armor-effect-readers' || github.base_ref", workflow)

if __name__ == "__main__":
    unittest.main()
