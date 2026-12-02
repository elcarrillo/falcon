# PorousFlowAdvectiveFluxSmooth

!syntax description /Kernels/PorousFlowAdvectiveFluxSmooth

## Description

`PorousFlowAdvectiveFluxSmooth` is [PorousFlowAdvectiveFlux](PorousFlowAdvectiveFlux.md)
with the full upwinding of the mobility replaced by a smooth, mass-conserving upwinding. It
shares its formulation with
[PorousFlowHeatAdvectionSmooth](PorousFlowHeatAdvectionSmooth.md).

In each element, PorousFlow forms for every fluid phase the Darcy flux out of each node $n$
without the mobility, $q_n$, and multiplies it by an upwinded mobility (see
[upwinding](porous_flow/upwinding.md)). Full upwinding uses the mobility $m_n$ of node $n$
itself where $q_n \geq 0$ (outflow), and distributes the total outflow among the inflow nodes
where $q_n < 0$, so that mass is conserved within the element. The residual therefore has a
kink at $q_n = 0$, and Newton's method can move a node back and forth between upwind and
downwind on successive iterations, for example at a condensation front where liquid and steam
flow in opposite directions. When this happens more than `full_upwind_threshold` times in a
time step, [PorousFlowAdvectiveFlux](PorousFlowAdvectiveFlux.md) switches the element to a
fallback scheme part way through the nonlinear solve. That changes the residual function
during the solve and can make the line search fail.

Here each node is split smoothly into an outflow part, with weight $w_n$, and an inflow part,
with weight $1 - w_n$:
\begin{equation*}
  w_n = s\left(\frac{q_n}{\epsilon}\right), \qquad
  \epsilon = \delta \sqrt{\textstyle\sum_k q_k^2},
\end{equation*}
where $s$ is the $C^1$ smoothstep that rises from 0 at $x \leq -1$ to 1 at $x \geq 1$, and
$\delta$ is the parameter `upwind_smoothing`. The flux out of node $n$ is
\begin{equation*}
  F_n = w_n m_n q_n + (1 - w_n)\, q_n \frac{O}{I}, \qquad
  O = \sum_k w_k m_k q_k, \qquad
  I = -\sum_k (1 - w_k)\, q_k .
\end{equation*}
This scheme

- conserves mass in each element, $\sum_n F_n = 0$;
- is identical to full upwinding when every $|q_n| \geq \epsilon$;
- is continuously differentiable in the $q_n$, and the derivatives of the weights are included
  in the Jacobian;
- does not use the fallback scheme, so the residual function does not change during a solve.

If all $q_n$ vanish, or $I \leq 0$ so that there is no inflow to distribute, full upwinding is
used for that phase in that element. `upwind_smoothing` may be set between 0 and 0.05, and
`upwind_smoothing = 0` gives the same results as
[PorousFlowAdvectiveFlux](PorousFlowAdvectiveFlux.md), including its fallback scheme.

## Example Input Syntax

!listing test/tests/porous_flow_water_vapor/steam_column_1d.i block=Kernels

!syntax parameters /Kernels/PorousFlowAdvectiveFluxSmooth

!syntax inputs /Kernels/PorousFlowAdvectiveFluxSmooth

!syntax children /Kernels/PorousFlowAdvectiveFluxSmooth
