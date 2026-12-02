# PorousFlowHeatConductionNodalT

!syntax description /Kernels/PorousFlowHeatConductionNodalT

## Description

`PorousFlowHeatConductionNodalT` implements the weak form of
\begin{equation*}
  -\nabla\cdot \left(\lambda \nabla T_h\right),
\end{equation*}
where $\lambda$ is the thermal conductivity at the quadrature points and $T_h$ is the
finite-element interpolant of the nodal temperatures,
\begin{equation*}
  \nabla T_h = \sum_k T_k \nabla \phi_k .
\end{equation*}

[PorousFlowHeatConduction](PorousFlowHeatConduction.md) instead uses the temperature
gradient computed at the quadrature points by the fluid-state material from the chain rule,
$\nabla T = (\partial T/\partial p) \nabla p + (\partial T/\partial h) \nabla h$. With a
pressure-enthalpy fluid state such as [PorousFlowWaterVapor](PorousFlowWaterVapor.md),
$\partial T/\partial h$ jumps when a quadrature point crosses the saturated-liquid or
saturated-vapor enthalpy ($\partial T/\partial h = 0$ in the two-phase region), so the
conductive flux is discontinuous in the nonlinear variables.

Here the residual depends on the nonlinear variables only through the nodal temperatures,
and their derivatives are only needed in the Jacobian. The conductive flux is continuous
wherever the temperature is a continuous function of pressure and enthalpy, and the residual
and Jacobian are consistent.

## Example Input Syntax

!listing test/tests/porous_flow_water_vapor/steam_column_1d.i block=Kernels

!syntax parameters /Kernels/PorousFlowHeatConductionNodalT

!syntax inputs /Kernels/PorousFlowHeatConductionNodalT

!syntax children /Kernels/PorousFlowHeatConductionNodalT
