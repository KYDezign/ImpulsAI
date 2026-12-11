from copy import deepcopy
import unittest
from dispatch_domain import read, target, validate

class DispatchValidation(unittest.TestCase):
    def setUp(self):
        self.data=deepcopy(read(target))

    def test_snapshot(self):
        validate(self.data)
        self.assertEqual(len(self.data['entities']),65)
        self.assertEqual(len(self.data['review']),14)

    def test_cycle(self):
        self.data['functions']['CDS']['parent']='MNPZ'
        with self.assertRaises(AssertionError): validate(self.data)

    def test_unresolved_target(self):
        self.data['chains'][0]['steps'][1]['target']='missing'
        with self.assertRaises(AssertionError): validate(self.data)

    def test_missing_fact(self):
        self.data['metrics']['AVT-6'][0]['fact']=None
        with self.assertRaises(AssertionError): validate(self.data)

    def test_valid_zero_and_invalid_observations(self):
        row=self.data['metrics']['AVT-6'][0]
        row['plan']=row['fact']=0
        validate(self.data)
        for field,value in [('unit',''),('id',''),('st',8),('fact',float('nan')),('plan',float('inf'))]:
            with self.subTest(field=field):
                old=row[field]
                row[field]=value
                with self.assertRaises(AssertionError):validate(self.data)
                row[field]=old

    def test_duplicate_metric(self):
        rows=self.data['metrics']['AVT-6']
        rows.append(deepcopy(rows[0]))
        with self.assertRaises(AssertionError): validate(self.data)

    def test_duplicate_binding(self):
        rows=list(self.data['entities'].values())
        rows[0]['editorLabel']=rows[1]['editorLabel']
        with self.assertRaises(AssertionError): validate(self.data)

if __name__=='__main__':
    unittest.main()
