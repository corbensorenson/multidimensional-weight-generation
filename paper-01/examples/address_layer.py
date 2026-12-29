# SPDX-License-Identifier: Apache-2.0
"""Teaching example: train four values that generate a 4 x 4 linear layer."""

from itertools import combinations

import torch
from torch import nn


class AddressLinear(nn.Module):
    """rule(output, input) selects a slot in the trainable outer vector."""

    def __init__(self, width, initial, rule):
        super().__init__()
        values = torch.as_tensor(initial)
        if values.ndim != 1 or not values.is_floating_point() or width < 1:
            raise ValueError("Use a positive width and a vector of floats")
        slots = torch.tensor([[rule(i, j) for j in range(width)] for i in range(width)],
                             device=values.device)
        if slots.dtype != torch.long or slots.min() < 0 or slots.max() >= len(values):
            raise ValueError("Each address must select a valid integer slot")
        self.outer = nn.Parameter(values.detach().clone())
        self.register_buffer("slots", slots)

    def forward(self, x):
        inner = self.outer[self.slots]
        return nn.functional.linear(x, inner)


def aligned(i, j):
    return (j - i) % 4  # clock positions relative to the output


def scrambled(i, j):
    return i ^ j  # swaps slots 1 and 3 in odd rows only


def rectangles(rows):
    """Count 2 x 2 submatrices with both diagonals constant."""
    pairs = list(combinations(range(4), 2))
    return sum(rows[a][c] == rows[b][d] and rows[a][d] == rows[b][c]
               for a, b in pairs for c, d in pairs)


def check(layer, rows, inputs, target):
    # The reference uses hand-written rows and 16 independent leaf weights.
    x = inputs.detach().requires_grad_()
    values = layer.outer.detach().tolist()
    dense = x.new_tensor([[values[k] for k in row] for row in rows], requires_grad=True)
    expected = x @ dense.T
    actual = layer(x)
    dx, dw = torch.autograd.grad((expected - target).square().mean(), (x, dense))
    gx, outer_grad = torch.autograd.grad((actual - target).square().mean(), (x, layer.outer))
    # A shared value receives the sum over its occurrences.
    sums = torch.stack([sum(dw[i, j] for i in range(4) for j in range(4)
                            if rows[i][j] == k) for k in range(4)])
    for got, want in [(actual, expected), (gx, dx), (outer_grad, sums)]:
        torch.testing.assert_close(got, want, rtol=1e-10, atol=1e-12)


def main():
    torch.set_num_threads(1)
    torch.set_num_interop_threads(1)
    rng = torch.Generator().manual_seed(17)
    x = torch.randn(64, 4, generator=rng, dtype=torch.float64)
    # Each position sees the same blend of itself and its two neighbours.
    target = 0.75 * x + 0.5 * x.roll(-1, 1) - 0.25 * x.roll(1, 1)
    initial = x.new_tensor([0.1, -0.2, 0.3, -0.4])
    layouts = [
        (aligned, [(0, 1, 2, 3), (3, 0, 1, 2), (2, 3, 0, 1), (1, 2, 3, 0)]),
        (scrambled, [(0, 1, 2, 3), (1, 0, 3, 2), (2, 3, 0, 1), (3, 2, 1, 0)]),
    ]
    counts = []
    for rule, rows in layouts:
        layer = AddressLinear(4, initial, rule)
        torch.testing.assert_close(layer.slots, torch.tensor(rows))
        if any(sorted(line) != list(range(4)) for line in [*rows, *zip(*rows)]):
            raise RuntimeError("Unequal reuse")
        counts.append(rectangles(rows))
        check(layer, rows, x, target)
        for _ in range(32):
            layer.zero_grad(set_to_none=True)
            loss = (layer(x) - target).square().mean()
            loss.backward()
            with torch.no_grad():
                layer.outer -= 0.1 * layer.outer.grad
        check(layer, rows, x, target)
        if torch.equal(layer.outer, initial) or not torch.isfinite(layer.outer).all():
            raise RuntimeError("Expected a finite update")
        print(rule.__name__, "outer:", layer.outer.detach().round(decimals=4).tolist(),
              "toy MSE:", f"{(layer(x) - target).square().mean().item():.6f}")
    if counts != [4, 12]:
        raise RuntimeError("Expected distinct layouts even after relabeling")
    print("PASS: 4 values, 16 weights, 4 uses each. Outputs and gradients agree.")


if __name__ == "__main__":
    main()
