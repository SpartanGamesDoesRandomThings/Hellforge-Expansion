# SHODAN 4.6 native source metadata import

Source: https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor_offline.lua (GPL-3.0; original SHODAN authorship retained).

Direct source inventory: {"rounds":225,"items":90,"kits":116,"parts":45,"weapons":170,"enemies":212,"stratagems":55,"statuses":34,"boosters":7,"animations":162}.

Runtime integration: named projectile records and existing selector aliases; exact resource-keyed weapon/enemy/stratagem metadata and booster descriptions; searchable item metadata and field descriptions; original SDK addresses, choices and persistence identifiers retained. Text IDs and animation mappings are stored; no native text-replacement or animation-edit control is claimed merely by importing their metadata.

Compatibility: HFE SDK/catalog 25480438 predates the SHODAN source's documented later layouts (projectile bounce offsets 180/184/188 versus HFE 176/180/184; status IDs shifted at 32). Numeric record names are marked 4.6 references, not authoritative current-build labels. No new donor IDs or unvalidated offsets added. Full editor parity remains incomplete; host and Windows CI and gameplay verification pending.
