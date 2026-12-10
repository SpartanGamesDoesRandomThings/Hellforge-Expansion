import unittest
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

if __name__ == "__main__":
    unittest.main()
