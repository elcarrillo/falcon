# PorousFlowHeatAdvectionSmooth

!syntax description /Kernels/PorousFlowHeatAdvectionSmooth

## Description

`PorousFlowHeatAdvectionSmooth` is [PorousFlowHeatAdvection](PorousFlowHeatAdvection.md)
with the full upwinding of the mobility replaced by a smooth, mass-conserving upwinding. The
mobility here is the product of enthalpy, density and relative permeability divided by
viscosity. The upwinding scheme, its parameter `upwind_smoothing`, and its properties are
described in [PorousFlowAdvectiveFluxSmooth](PorousFlowAdvectiveFluxSmooth.md).
`upwind_smoothing = 0` gives the same results as
[PorousFlowHeatAdvection](PorousFlowHeatAdvection.md).

The same value of `upwind_smoothing` should normally be used in this kernel and in
[PorousFlowAdvectiveFluxSmooth](PorousFlowAdvectiveFluxSmooth.md), so that heat is advected
with the same upwind weights as mass.

## Example Input Syntax

!listing test/tests/porous_flow_water_vapor/steam_column_1d.i block=Kernels

!syntax parameters /Kernels/PorousFlowHeatAdvectionSmooth

!syntax inputs /Kernels/PorousFlowHeatAdvectionSmooth

!syntax children /Kernels/PorousFlowHeatAdvectionSmooth
