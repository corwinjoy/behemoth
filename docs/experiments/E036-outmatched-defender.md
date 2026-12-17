# E036 — the defender that does not last to its muster

Status: done on the laptop, 16 December. Branch `selfplay`. Nothing changed in the battle AI.

The report (E014 section 7, the Marsh at 36): the AI's defender seldom lasts to its round-4
muster, where the user, defending the same battle, hung back, mustered a Troll and killed both
Gargoyles and a Warlock.

## What was measured

`battle_lab --batch` now also prints how often the defender mustered, the last round, and the
creatures (and their worth) each side lost. `tests/scenarios/outmatched.txt` has ten defences
that will probably lose and have a muster to wait for; the first is the user's battle.

The attacker is the deep player throughout. Two trial defenders (not kept): one that stands
where it is until its muster, and one that plans by the one-ply evaluation until then.

The Marsh at 36 alone, 100 battles a row:

| Defender | Mustered | Attacker's creatures lost |
|---|---|---|
| deep | 25% | 1.78 |
| fast (one-ply) | 62% | 1.66 |
| deep, standing still till the muster | 34% | 1.52 |
| deep, one-ply plans till the muster | 29% | 1.78 |

The suite, 40 battles of each of the ten (400 a row):

| Defender | Defender wins | Mustered | Attacker's creatures lost (worth) | Attacker's points |
|---|---|---|---|---|
| deep | 2.0% | 21.5% | 1.92 (29.4) | 49.6 |
| fast (one-ply) | 0.0% | 21.8% | 1.77 (26.5) | 51.8 |
| deep, standing still till the muster | 0.0% | 24.0% | 1.56 (23.6) | 52.9 |
| deep, one-ply plans till the muster | 1.0% | 18.5% | 1.70 (25.4) | 50.2 |

## Verdict

**Waiting for the muster is not the fix, and the deep defender is not passive.** It is the best
of the four on what counts - what the attacker loses, and the few wins - and it gets there by
coming out. Standing still raises the musters a little and costs a fifth of the damage: the
deep attacker reaches a waiting defence and kills it by round 3 all the same (the muster comes
in about one battle in five whoever defends). In the Marsh the one-ply defender does muster
far more often (62%), and still takes less from the attacker.

What is left of the report is a general gap in battle play: the user took three creatures where
the AI's defenders average under two (deep against deep, both Gargoyles and a Warlock or better
came 11 times in 80). No rule tried here closes it.

Not tried: declining a muster in a lost battle (it adds to the attacker's points; the user's
remark of 16 December). The muster comes in a fifth of these battles, and those are the ones
going best, so it is a small case.
