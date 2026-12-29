# Train a layer from four values

[Project overview](../README.md) · [Study results](../results/README.md) · [Python source](address_layer.py)

This optional teaching example generates its own inputs. The target deliberately favors one layout, so the printed training errors are a demonstration only. The project’s core checks work without PyTorch.

## Try it

With PyTorch already available, run this command from the `paper-01` folder.

```sh
python3 -B examples/address_layer.py
```

The script runs on one CPU thread. It prints the four learned values and mean squared error for each rule, then reports whether the output and gradient checks passed. Nothing is downloaded or saved.

## Choose a rule

Imagine four sensors evenly spaced around a ring. At each position we want the same blend of the current reading and its two neighbors. Moving every sensor one step around the ring should move the outputs one step too.

For output `i` and input `j`, use their clockwise offset `(j - i) % 4` as the address. In the first row the addresses are `0 1 2 3`. In the next they are `3 0 1 2`. Both rows use slot 1 for the next sensor. A change to that one value affects four connections.

```python
from examples.address_layer import AddressLinear, aligned

layer = AddressLinear(4, [0.1, -0.2, 0.3, -0.4], aligned)
```

Pass a floating tensor with four features on its last axis. The layer takes its floating type from the initial values. Use `layer.to(x)` to match an input tensor. Only `layer.outer` is trainable. The integer address table is a fixed buffer. Each forward pass builds the full 4 × 4 weight matrix, so the smaller parameter count alone tells you little about memory or speed.

To adapt it, choose a width, initial values and a function mapping each output–input pair to an integer slot. Start with a relationship you expect to hold across several connections. Check by hand which connections change together when you edit one slot.

## Make a fair control

Keep inputs, targets, initial values and all 32 gradient steps identical. Both rules use each of the four values exactly once per row and column. The scrambled rule uses bitwise XOR, swapping slots 1 and 3 only in odd rows. This breaks the consistent meaning of “next sensor.”

Renaming all the slots would leave the groups intact. To check for a deeper relabeling, count rectangles whose opposite corners match in both diagonals. Permuting rows, columns or slot names preserves that count. Here it changes from 4 to 12.

Before and after training, the script checks each layer against a hand-written layout with 16 independent weights. The outputs and input gradients must agree. Each outer gradient must equal the sum of the four corresponding dense gradients. If you change the rule, update the independent reference and reuse checks too.
