# Design rules: generated kernels

These rules are for Z4cowGPU, WeylScalo and ADMconstraints. Each evaluates tensor equations on the grid: the equations are stated in Wolfram, the kernels that evaluate them are generated, and handwritten C++ gives a kernel its storage and its loop.

They add to the rules of `design-rules.md`, which is read first and says how a rule is held.

- Source: an equation is stated once, in Wolfram, with the tensors in it. The code that evaluates it is generated, and is changed by changing the statement and generating again.
- Architecture: the layout makes it obvious where new code belongs. What the equations say is in Wolfram, what Cactus is told is in the ccl files, and the handwritten C++ joins the two.
- Boundaries: generated and handwritten code meet at a defined interface.
