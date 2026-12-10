Install and enable alongside HellForge Expansion 0.7.9. Open F7, then F9 to arrange the live menu. Save keeps your layout in the session settings and writes expansion-dev-design-v4.txt to Downloads. Ship the runtime ZIP alone. Replace its assets/expansion-design.txt with your export to distribute that layout. Both packages include their prebuilt Windows DLL for build 25480438.

To package a saved design with Python 3, run the following with paths to your runtime ZIP and saved design. It creates a new ZIP and preserves the compiled DLL.
python tools/publish_layout.py HellForge-Expansion-0.7.9.zip expansion-dev-design-v4.txt HellForge-Expansion-Custom.zip
