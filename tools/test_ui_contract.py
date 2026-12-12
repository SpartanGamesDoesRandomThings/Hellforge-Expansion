import unittest
from check_ui_contract import catalog_index,help_losses,lost,SETTING,ordered_subsequence
class ContractTests(unittest.TestCase):
    def test_placement(self):
        row={"cat":"weapons","target":"A","key":"damage","label":"Damage"}
        def doc(section,rows):
            return [{"objects":[{"id":"A","category":"primary","page":[{"key":section,"rows":rows}]}]}]
        old_obj,old_rows=catalog_index(doc("damage",[row]))
        new_obj,new_rows=catalog_index(doc("handling",[row]))
        self.assertEqual(old_obj,new_obj)
        self.assertTrue(old_rows-new_rows)
        self.assertFalse(old_rows-catalog_index(doc("damage",[dict(row,label="Better"),dict(row,key="new")]))[1])
        failures=[];lost("removed",old_rows,set(),failures);self.assertTrue(failures)
    def test_help(self):
        old={"a":"Higher values increase speed. 0.5x halves it.","b":"Damage dealt."}
        self.assertEqual(help_losses(old,{"a":"Speed.","b":""}),{"a","b"})
        self.assertFalse(help_losses(old,{"a":"Lower values slow movement; 0.5x halves speed.","b":"Damage inflicted."}))
    def test_route_order(self):
        self.assertTrue(ordered_subsequence(["armor","weapons"],["new","armor","other","weapons"]))
        self.assertFalse(ordered_subsequence(["armor","weapons"],["weapons","armor"]))
        self.assertFalse(ordered_subsequence(["armor","weapons"],["weapons"]))
    def test_setting(self):
        self.assertEqual(SETTING.findall('{"label","",0ULL,0,HF_TYPE_U32,0,9,"Help",0,"B-01 Tactical","extended.armor.passive",0,0,2,"now"},'),[("B-01 Tactical","extended.armor.passive")])
if __name__=="__main__":
    unittest.main()
