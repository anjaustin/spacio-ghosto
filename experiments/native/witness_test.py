"""Tests of witness.py written from the rule, every expectation worked by hand."""
import os, subprocess, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import witness as W

HERE = os.path.dirname(os.path.abspath(__file__))

def counts(text, delays=None, cuts=(), own=False):
    net = W.Net(text)
    if delays is None:
        delays = [d for _, _, d in net.wires]
    c, final = W.witness(net, delays, cuts, own)
    return c, (W.state(net, final) if final is not None else None)

def tup(c):
    return (c['starts'], c['collided'], c['flip'], c['ends'], c['nocut'], c['atcut'], c['good'])

class Rule(unittest.TestCase):
    def test_column_north(self):
        # site0 bit 0: north to site1 (bit0 -> 1); site1 bit 0: north, leaves (bit1 -> 1)
        c, s = counts('column a 2\ninput a.0 at 0\n', own=True)
        self.assertEqual(tup(c), (1, 0, 0, 0, 0, 0, 1)); self.assertEqual(s, '3')
    def test_grid_east_then_north(self):
        # 2x2 start 1: t0 site0 bit1 east -> site1; t1 site1 bit0 north -> site3; t2 site3 north, leaves
        c, s = counts('grid g 2 2 start 1\ninput g.0 at 0\n', own=True)
        self.assertEqual(s, 'a')
        net = W.Net('grid g 2 2 start 1\ninput g.0 at 0\n')
        bits = list(net.bits)
        self.assertEqual(W.run(net, [], bits, []), (False, False, {1, 2}))
    def test_east_edge_leaves(self):
        # 2x1 start 3: site0 east -> site1 (t1), site1 east leaves; both bits end 0
        c, s = counts('grid g 2 1 start 3\ninput g.0 at 0\n', own=True)
        self.assertEqual(s, '0')
    def test_top(self):
        # g.top of a 2x3 grid is site 5; it leaves at once either way and its bit flips
        c, s = counts('grid g 2 3\ninput g.top at 0\n', own=True)
        self.assertEqual(s, '20')
    def test_two_pulses_one_site_in_turn(self):
        # column 1: two pulses on ticks 0 and 1 flip the bit twice
        c, s = counts('column a 1 start 1\ninput a.0 at 0 times 2\n', own=True)
        self.assertEqual(s, '1')
    def test_train(self):
        net = W.Net('ticks 9\ncolumn a 1\ninput a.0 at 1 every 3 times 4\nmaybe a.0 at 0 times 3\n')
        self.assertEqual(net.inputs, [(1, 0), (4, 0), (7, 0)])       # tick 10 left out
        self.assertEqual(net.maybes, [(0, 0), (1, 0), (2, 0)])

class Faults(unittest.TestCase):
    def test_two_inputs(self):
        c, s = counts('column a 1\ninput a.0 at 3\ninput a.0 at 3\n')
        self.assertEqual(tup(c), (2, 2, 0, 0, 0, 0, 0))
    def test_input_meets_moving(self):
        # bit of g.0 set: the pulse is on g.1 at tick 1, where an input comes
        c, s = counts('grid g 2 1\ninput g.0 at 0\ninput g.1 at 1\n')
        self.assertEqual(tup(c), (4, 2, 0, 0, 0, 0, 2))
    def test_two_moving_meet(self):
        # 2x2: pulse A on site 0 at t0 going east (bit0=1) is on site 1 at t1... B must also arrive on a
        # shared site: A from site 0 north (bit0=0) to site 2 at t1; B on site 2 at t0 going east to 3.
        # Take A on 0 at t0, B on 3's west neighbour: A: 0 -east-> 1 -north-> 3 (t2); B on 2 at t1 -east-> 3 (t2)
        text = 'grid g 2 2\ninput g.0 at 0\ninput g.2 at 1\n'
        # they meet on site 3 at tick 2 iff bit0=1, bit1=0, bit2=1: 2 of 16 starts (bit3 free);
        # and if bit0=0, A is on site 2 at tick 1, where B is put: 8 more starts
        c, s = counts(text)
        self.assertEqual(tup(c), (16, 10, 0, 0, 0, 0, 6))
    def test_two_moving_meet_at_the_end(self):
        # as above but the meeting would be on tick 2 = T: counted a collision (2 starts); the 8 starts
        # with bit0=0 collide on tick 1; of the other 6, bit0=1 puts A on site 1 at tick 1 = T-1:
        # it then moves north onto site 3 (bit1=0, 2 left after the 2 collisions) or leaves east (bit1=1, 4);
        # B on site 2 at tick 1 moves onto site 3 if bit2=1, else leaves north.
        # not colliding, bit0=1: (bit1,bit2) = (0,0) A inside: 2 starts; (1,1) B inside: 2; (1,0) none: 2 good
        c, s = counts('ticks 2\ngrid g 2 2\ninput g.0 at 0\ninput g.2 at 1\n')
        self.assertEqual(tup(c), (16, 10, 0, 4, 0, 0, 2))
    def test_wire_meets_input(self):
        base = 'column a 1\ncolumn b 1\nwire a.0 -> b.0 delay 3\ninput a.0 at 0\n'
        self.assertEqual(tup(counts(base + 'input b.0 at 3\n')[0]), (4, 4, 0, 0, 0, 0, 0))
        self.assertEqual(tup(counts(base + 'input b.0 at 2\n')[0]), (4, 0, 0, 0, 0, 0, 4))
        self.assertEqual(tup(counts(base + 'input b.0 at 2\n', delays=[2])[0]), (4, 4, 0, 0, 0, 0, 0))
    def test_two_wires_meet(self):
        text = 'column a 1\ncolumn b 1\ncolumn c 1\nwire a.0 -> c.0 delay 5\nwire b.0 -> c.0 delay 4\ninput a.0 at 0\ninput b.0 at 1\n'
        self.assertEqual(tup(counts(text)[0]), (8, 8, 0, 0, 0, 0, 0))
        self.assertEqual(tup(counts(text, delays=[5, 5])[0]), (8, 0, 0, 0, 0, 0, 8))
    def test_maybe(self):
        # the two maybe pulses collide only when both come: 1 of 4 choices, times 2 bit settings
        c, s = counts('column a 1\nmaybe a.0 at 3\nmaybe a.0 at 3\n')
        self.assertEqual(tup(c), (8, 2, 0, 0, 0, 0, 6))
    def test_flip_inside(self):
        # pulse on site0 at 4; on site2 at tick 6 iff bit0=0 and bit1=0: 2 of 8 starts
        text = 'ticks 20\ncolumn a 3\ninput a.0 at 4\nflip a at 6\n'
        self.assertEqual(tup(counts(text)[0]), (8, 0, 2, 0, 0, 0, 6))
        # own start 1: the pulse leaves east at 4 (bit0 -> 0), then 000 is flipped to 111
        c, s = counts('ticks 20\ncolumn a 3 start 1\ninput a.0 at 4\nflip a at 6\n', own=True)
        self.assertEqual((tup(c), s), ((1, 0, 0, 0, 0, 0, 1), '7'))
    def test_flip_before_pulses_of_its_tick(self):
        # column 2 start 0, flip at 4 makes 11, the input of tick 4 reads 1 and leaves east: state 2
        c, s = counts('ticks 20\ncolumn a 2\ninput a.0 at 4\nflip a at 4\n', own=True)
        self.assertEqual((tup(c), s), ((1, 0, 0, 0, 0, 0, 1), '2'))
    def test_flip_wire(self):
        text = 'ticks %d\ncolumn a 1\ncolumn b 1\nwire a.0 -> b.0\ninput a.0 at 4\nflip b at 6\n'
        self.assertEqual(tup(counts(text % 20, delays=[2])[0]), (4, 0, 4, 0, 0, 0, 0))   # delivered at 6
        self.assertEqual(tup(counts(text % 20, delays=[1])[0]), (4, 0, 0, 0, 0, 0, 4))   # delivered at 5
        self.assertEqual(tup(counts(text % 10, delays=[64])[0]), (4, 0, 4, 0, 0, 0, 0))  # past the end
        # a wire fed after the flip is no fault, nor one falling past the end without a flip
        text = 'ticks 10\ncolumn a 1\ncolumn b 1\nwire a.0 -> b.0\ninput a.0 at 7\nflip b at 6\n'
        self.assertEqual(tup(counts(text, delays=[64])[0]), (4, 0, 0, 0, 0, 0, 4))
    def test_collision_after_bad_flip_counts_as_collided(self):
        text = 'ticks 20\ncolumn a 3\ninput a.0 at 4\nflip a at 6\ninput a.0 at 9\ninput a.0 at 9\n'
        self.assertEqual(tup(counts(text)[0]), (8, 8, 0, 0, 0, 0, 0))
    def test_ends_inside(self):
        # on site 3 at tick 700 iff bits 0,1,2 are 0: 32 of 256; on site 2 at 699 iff bits 0,1 are 0: 64
        text = 'ticks 700\ncolumn g 8 start 1\ninput g.0 at 697\n'
        self.assertEqual(tup(counts(text, cuts=[640, 700])[0]), (256, 0, 0, 32, 0, 0, 224))
        self.assertEqual(tup(counts(text, cuts=[699, 700])[0]), (256, 0, 0, 32, 0, 64, 224))
    def test_cannot_cut_run(self):
        # ticks 642, a pulse inside after ticks 1..640 except nowhere useful: column 8 walked from 636
        # pulse on site0 at 636, north each tick while bits are 0: inside after 636..642 for all-zero.
        # cuts possible at 2..636 anyway (e.g. 2 + 640), so every start can be cut.
        text = 'ticks 642\ncolumn g 8\ninput g.0 at 636\n'
        c, s = counts(text)
        self.assertEqual((c['nocut'], c['ends']), (0, 4))      # on site 6 at 642 iff bits 0..5 are 0 (6, 7 free)
        # ticks 641 and a pulse inside after tick 639 (so no program may end at 640): the only
        # cuts of 641 are e in 1..640 with e>=2 and 641-e>=2, so e in 2..639: still possible.
        # A run of 1281 = 640+641 needs a cut in 641..1279 after one at <= 640, or 2 cuts.
        self.assertTrue(W.can_cut(1281, [], {640}))

class Cut(unittest.TestCase):
    def test_short(self):
        self.assertFalse(W.can_cut(1, [], set()))
        self.assertTrue(W.can_cut(2, [], set()))
        self.assertTrue(W.can_cut(640, [], set(range(1, 640))))
        self.assertTrue(W.can_cut(641, [], set()))
    def test_641(self):
        self.assertFalse(W.can_cut(641, [], set(range(1, 640))))        # only 640 free: last program 1 tick
        self.assertTrue(W.can_cut(641, [], set(range(1, 641)) - {639}))
        self.assertFalse(W.can_cut(641, [], set(range(1, 641)) - {1}))  # first program 1 tick
    def test_long(self):
        full = set(range(1, 2000))
        self.assertTrue(W.can_cut(2000, [], full - {600, 1200, 1800}))
        self.assertFalse(W.can_cut(2000, [], full - {600, 1300}))
        self.assertFalse(W.can_cut(2000, [], full))
        self.assertFalse(W.can_cut(1282, [], set(range(1, 1282)) - {640, 641}))
        self.assertTrue(W.can_cut(1282, [], set(range(1, 1282)) - {640, 642}))
    def test_flips(self):
        self.assertTrue(W.can_cut(100, [50], set()))
        self.assertFalse(W.can_cut(100, [50], {50}))
        self.assertFalse(W.can_cut(100, [1], set()))
        self.assertFalse(W.can_cut(100, [99], set()))
        self.assertFalse(W.can_cut(100, [50, 51], set()))
        self.assertTrue(W.can_cut(100, [0, 50, 52], set()))
        self.assertTrue(W.can_cut(1300, [650], set(range(1, 1300)) - {650, 20, 700}))
        self.assertFalse(W.can_cut(1300, [650], set(range(1, 1300)) - {650, 700}))

class File(unittest.TestCase):
    def test_default_ticks(self):
        for at, want in ((0, 640), (576, 640), (577, 1217), (65000, 65536)):
            self.assertEqual(W.Net('column a 1\ninput a.0 at %d\n' % at).ticks, want)
        self.assertEqual(W.Net('column a 1\nflip a at 600\n').ticks, 1240)
        self.assertEqual(W.Net('column a 1\nmaybe a.0 at 0 every 100 times 7\n').ticks, 1240)
        self.assertEqual(W.Net('ticks 50 # c\ncolumn a 1\ninput a.0 at 600\n').ticks, 50)
    def test_unsupported(self):
        for text in ('governor g 3 16\n', 'column a 2\ninput a.in at 0\n', 'column a 2\ninput a.2 at 0\n',
                     'column a 2 start 4\n', 'column a 2\ninput a.0 at 0 every 3\n', 'column a 2\ncolumn a 2\n',
                     'column a 2\nwire a.0 -> a.1 delay x\n', 'ticks 70000\n', 'column a 2\nreset a at 0\n',
                     'column a 2\ninput b.0 at 0\n', 'grid g 2\n', 'column a 2\nflip a at\n'):
            with self.assertRaises(W.Unsupported, msg=text):
                W.Net(text)

class CommandLine(unittest.TestCase):
    def go(self, text, *args):
        with tempfile.NamedTemporaryFile('w', suffix='.net', delete=False) as f:
            f.write(text)
        try:
            p = subprocess.run([sys.executable, os.path.join(HERE, 'witness.py'), f.name] + list(args),
                               capture_output=True, text=True)
        finally:
            os.unlink(f.name)
        return p.returncode, p.stdout, p.stderr.strip()
    def test_line(self):
        self.assertEqual(self.go('ticks 700\ncolumn g 8 start 1\ninput g.0 at 697\n', '--cuts', '699,700'),
            (0, 'starts 256 collided 0 flip-not-at-rest 0 ends-inside 32 cannot-be-cut 0 inside-at-a-given-cut 64 good 224\n', ''))
    def test_own(self):
        self.assertEqual(self.go('grid g 2 2 start 1\ncolumn b 3\nwire g.3 -> b.0 delay 9\ninput g.0 at 0\n', '--own', '--delays', '2'),
            (0, 'starts 1 collided 0 flip-not-at-rest 0 ends-inside 0 cannot-be-cut 0 inside-at-a-given-cut 0 good 1\nstate a 7\n', ''))
    def test_own_no_state_when_collided(self):
        self.assertEqual(self.go('column a 1\ninput a.0 at 3\ninput a.0 at 3\n', '--own'),
            (0, 'starts 1 collided 1 flip-not-at-rest 0 ends-inside 0 cannot-be-cut 0 inside-at-a-given-cut 0 good 0\n', ''))
    def test_exit_2(self):
        self.assertEqual(self.go('counter c 3\n'), (2, '', 'unsupported'))
        self.assertEqual(self.go('column a 17\n'), (2, '', 'too many starts'))
        self.assertEqual(self.go('column a 9\nmaybe a.0 at 0 times 8\n'), (2, '', 'too many starts'))
        self.assertEqual(self.go('column a 17\n', '--own')[0], 0)
        self.assertEqual(self.go('column a 1\ncolumn b 1\nwire a.0 -> b.0\n')[0], 2)
        self.assertEqual(self.go('column a 1\ncolumn b 1\nwire a.0 -> b.0\n', '--delays', '1,2')[0], 2)

if __name__ == '__main__':
    unittest.main()
