# Live backdrop (HellForge upstream proposal)

Target: [SkyeShade/HellForge@4526d162fef4bb54069143d30fb25aabfcf749be](https://github.com/SkyeShade/HellForge/commit/4526d162fef4bb54069143d30fb25aabfcf749be). Apply `git apply --check` then `git apply` to a separate upstream checkout using `hellforge-live-backdrop.patch`. This is a source proposal, not a released loader or validated binary.

The existing snapshot behavior remains available. The new append-only callback requests one fresh GPU capture per frame, reuses resources, and separates live and snapshot textures. D3D11 and D3D12 capture before rendering overlay foreground; no CPU readback is introduced. Per-frame blur has GPU cost. Existing SDR/HDR shaders and failure fallback are retained. The accompanying graphics test changes the scene color across frames, checks live movement, unchanged snapshot semantics and crisp foreground. Upstream build and actual D3D11/D3D12 SDR/HDR validation are still required. Verify resize, format changes and simultaneous snapshot/live screens, and compare GPU timing with blur off. Do not replace installed loader files manually with an unverified build.

HFE's companion implementation calls the new callback only when the runtime size and pointer support it. On existing HellForge builds, it uses live dimming and reports the limitation rather than freezing the scene.
