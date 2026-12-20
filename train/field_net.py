#!/usr/bin/env python3
"""Fit the field network (ai/field_net.h) to battles recorded by battle_lab --record.

    train/.venv/bin/python train/field_net.py ROWS... --save FILE [--hidden 32] [--epochs 8] [--check]

Of every creature on the field at the start of a maneuver: was it kept when the battle ended
(log-loss); and of the battle: the points and late arrivals to come (squared error). Held out:
the last twentieth of every file. Prints the held-out log-loss beside that of guessing the
overall share kept, and - with --check - what the saved network makes of the first rows of the
first file, to set beside `battle_lab --field-net FILE --field-check ROWS`.
"""
import argparse
import struct

import numpy as np
import torch
from torch import nn

F, G, U = 20, 19, 16  # kFieldUnit, kFieldGlobal, kMaxUnits
ROW = G + U * F + U + 1


class Net(nn.Module):
    def __init__(self, h):
        super().__init__()
        self.phi = nn.Sequential(nn.Linear(F + G, h), nn.ReLU(), nn.Linear(h, h), nn.ReLU())
        self.rho = nn.Sequential(nn.Linear(3 * h + G, h), nn.ReLU(), nn.Linear(h, 1))
        self.tau = nn.Sequential(nn.Linear(2 * h + G, h), nn.ReLU(), nn.Linear(h, 1))

    def forward(self, g, u):
        here = u[:, :, :1]                                    # 1 where a creature is fighting
        gu = g[:, None, :].expand(-1, U, -1)
        tok = self.phi(torch.cat([u, gu], 2)) * here
        att = u[:, :, 2:3]
        a, d = (tok * att).sum(1), (tok * (1 - att)).sum(1)   # dead rows are zero in both
        same = att * a[:, None, :] + (1 - att) * d[:, None, :]
        other = att * d[:, None, :] + (1 - att) * a[:, None, :]
        kept = self.rho(torch.cat([tok, same, other, gu], 2)).squeeze(2)
        return kept, self.tau(torch.cat([a, d, g], 1)).squeeze(1)


def split(rows):
    r = torch.from_numpy(rows)
    return r[:, :G], r[:, G:G + U * F].reshape(-1, U, F), r[:, G + U * F:G + U * F + U], r[:, -1]


def loss(net, g, u, kept, extra):
    k, e = net(g, u)
    here = u[:, :, 0]
    bce = (nn.functional.binary_cross_entropy_with_logits(k, kept, reduction="none") * here).sum() / here.sum()
    return bce, ((e - extra) ** 2).mean()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("rows", nargs="+")
    ap.add_argument("--save", required=True)
    ap.add_argument("--hidden", type=int, default=32)
    ap.add_argument("--epochs", type=int, default=8)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    files = [np.fromfile(p, dtype=np.float32).reshape(-1, ROW) for p in a.rows]
    train = np.concatenate([f[:len(f) - len(f) // 20] for f in files])
    held = np.concatenate([f[len(f) - len(f) // 20:] for f in files])
    dev = "cuda" if torch.cuda.is_available() else "cpu"
    torch.manual_seed(1)
    net = Net(a.hidden).to(dev)
    opt = torch.optim.Adam(net.parameters(), 1e-3)
    tr, he = [x.to(dev) for x in split(train)], [x.to(dev) for x in split(held)]
    for epoch in range(a.epochs):
        net.train()
        order = torch.randperm(len(train), device=dev)
        for i in range(0, len(order), 4096):
            idx = order[i:i + 4096]
            bce, mse = loss(net, *[x[idx] for x in tr])
            opt.zero_grad()
            (bce + mse).backward()
            opt.step()
    net.eval()
    with torch.no_grad():
        bce, mse = loss(net, *he)
        here = he[1][:, :, 0]
        share = (tr[2] * tr[1][:, :, 0]).sum() / tr[1][:, :, 0].sum()
        guess = -((he[2] * here) * share.log() + ((1 - he[2]) * here) * (1 - share).log()).sum() / here.sum()
    print(f"{len(train)} rows, {len(held)} held out: held-out log-loss {bce.item():.4f} (guessing the share kept, {share.item():.3f}: {guess.item():.4f}), "
          f"extra rms {mse.item() ** 0.5 * 100:.1f} points (its spread {he[3].std().item() * 100:.1f})")
    with open(a.save, "wb") as out:  # the order ai/field_net.cpp reads: phi, rho, tau; each layer its weights (row-major) then its biases
        out.write(b"BHF1" + struct.pack("3i", F, G, a.hidden))
        for seq in (net.phi, net.rho, net.tau):
            for layer in seq:
                if isinstance(layer, nn.Linear):
                    out.write(layer.weight.detach().cpu().numpy().astype(np.float32).tobytes())
                    out.write(layer.bias.detach().cpu().numpy().astype(np.float32).tobytes())
    if a.check:
        with torch.no_grad():
            g, u, _, _ = [x.to(dev) for x in split(files[0][:5])]
            k, e = net(g, u)
            for i in range(len(g)):
                print(f"{e[i].item():.4f} " + " ".join(f"{torch.sigmoid(k[i, j]).item():.4f}" for j in range(U) if u[i, j, 0] != 0))


if __name__ == "__main__":
    main()
