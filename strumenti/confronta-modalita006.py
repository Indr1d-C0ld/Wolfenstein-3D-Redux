"""Confronto offline dei piani ECWolf prima della serializzazione WAD."""
import json
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "mod"))
from converti import geometry, pos

def compare(m):
    tiles, visit, doors = geometry(m, True)
    walls, fight, gates = geometry(m, False)
    enemies = [pos(e) for e in m["entities"] if e["type"] == "enemy"]
    expected = visit.copy()
    for p in enemies:
        if expected[p] or tiles[p] not in range(108, 112):
            raise ValueError(f"Seme {m['seed']}, guardia su cella occupata {p}")
        expected[p] = 108
    if tiles != walls or doors != gates or 108 in visit or fight != expected:
        raise ValueError(f"Seme {m['seed']}, differenza inattesa")
    return len(enemies)

if __name__ == "__main__":
    js = """import {generate} from './005-generatore/genera.mjs';
    for(let i=0;i<1000;i++) console.log(JSON.stringify(generate(i)))"""
    batch = subprocess.check_output(["node", "--input-type=module", "-e", js], cwd=root)
    counts = []
    for seed, line in enumerate(batch.splitlines()):
        m = json.loads(line)
        if seed != m["seed"]:
            raise ValueError("Sequenza dei semi errata")
        counts.append(compare(m))
    if len(counts) != 1000:
        raise ValueError("Lotto incompleto")
    print(f"{len(counts)} coppie conformi, {sum(counts)} guardie, da {min(counts)} a {max(counts)} per mappa.")
