# Design rules

These rules are for Z4cowGPU, WeylScalo and ADMconstraints. Each evaluates tensor equations on the grid: the equations are stated in Wolfram, the kernels that evaluate them are generated, and handwritten C++ gives a kernel its storage and its loop.

The thorns are converging on the rules. Code that predates a rule is not a pattern to copy, and a change does not move a thorn further from one. AI coding agents and humans copy existing patterns and take the shortest path to a working change, so each change leaves that path closer to the correct one.

- Data: a design is its data structures and their relationships, what a thing holds, who writes it and who reads it; the code follows from them.
- Abstraction: a new semantic level at which one can be exact, not a way to be vague. A thing a layer cannot name exactly is not named there.
- Source: an equation is stated once, in Wolfram, with the tensors in it. The code that evaluates it is generated, and is changed by changing the statement and generating again.
- Architecture: the layout makes it obvious where new code belongs. What the equations say is in Wolfram, what Cactus is told is in the ccl files, and the handwritten C++ joins the two.
- Boundaries: a component has a defined interface, with few cross-cutting dependencies. Generated and handwritten code meet at one, and a thorn reaches another thorn through what Cactus declares.
- Types: a class of bugs is made impossible by code, not by convention or review; an invariant is encoded in the type system, so that misuse fails at compile time and is never thought about again.
