import base64
import unittest
from pathlib import Path
from publish_studio_layout import ASSET, publish, validate


class PublisherTests(unittest.TestCase):
    def test_real_layout(self):
        validate((Path(__file__).resolve().parents[1] / ASSET).read_bytes())

    def test_rejected_layout(self):
        for row in ('I "short" 1', 'O "page"', 'X "action" "run"'):
            with self.subTest(row=row), self.assertRaises(ValueError):
                validate(("HFE_DESIGN_4 0 1 0 1\n"+row).encode())

    def test_preview_stale_and_publish(self):
        base = "a"*64
        layout = b'HFE_DESIGN_4 0 1 0 1\nO "tabs" "items"\n'
        writes = []
        def api(path, data=None):
            if path.startswith("git/ref/"): return {"object":{"sha":base}}
            if path.startswith("contents/"): return {"content":base64.b64encode(b"HFE_DESIGN_4 0 1 0 1\n")}
            if path.startswith("git/commits/"): return {"tree":{"sha":"base-tree"}}
            writes.append((path,data))
            return {"sha":path,"html_url":"test-pr"}
        publish(layout, base, "test/repo", False, api)
        self.assertFalse(writes)
        with self.assertRaises(ValueError):
            publish(layout, "b"*64, "test/repo", True, api)
        self.assertFalse(writes)
        publish(layout, base, "test/repo", True, api)
        self.assertEqual([p for p,_ in writes], ["git/blobs","git/trees","git/commits","git/refs","pulls"])
        self.assertEqual(writes[1][1]["tree"][0]["path"], ASSET)
        self.assertTrue(writes[3][1]["ref"].startswith("refs/heads/studio-design/"))
        self.assertEqual(writes[-1][1]["base"], "develop")


if __name__ == "__main__":
    unittest.main()
