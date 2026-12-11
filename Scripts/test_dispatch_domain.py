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

    def test_duplicate_binding(self):
        rows=list(self.data['entities'].values())
        rows[0]['editorLabel']=rows[1]['editorLabel']
        with self.assertRaises(AssertionError): validate(self.data)

if __name__=='__main__':
    unittest.main()
