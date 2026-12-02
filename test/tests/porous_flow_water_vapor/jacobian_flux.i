# Jacobian check for PorousFlowAdvectiveFluxSmooth, PorousFlowHeatAdvectionSmooth and
# PorousFlowHeatConductionNodalT, with the PorousFlowWaterVaporConsistent fluid state.
# Only the flux kernels are included: with time derivatives the storage terms dominate the
# Jacobian and the comparison becomes insensitive to the fluxes.
# The enthalpy increases along x from compressed liquid, through the two-phase region, to
# superheated steam, so the elements contain nodes in different phase states. The pressure
# varies in x and y, and gravity acts in -y, so the nodal Darcy fluxes change sign.

[Mesh]
  [gen]
    type = GeneratedMeshGenerator
    dim = 2
    nx = 3
    ny = 3
    xmax = 3
    ymax = 3
  []
[]

[GlobalParams]
  PorousFlowDictator = dictator
  gravity = '0 -9.81 0'
[]

[UserObjects]
  [dictator]
    type = PorousFlowDictator
    porous_flow_vars = 'pliquid h'
    number_fluid_phases = 2
    number_fluid_components = 1
  []
  [pc]
    type = PorousFlowCapillaryPressureConst
    pc = 0
  []
  [water_vapor]
    type = PorousFlowWaterVaporConsistent
    water_fp = water
    capillary_pressure = pc
  []
[]

[FluidProperties]
  [water]
    type = Water97FluidProperties
  []
[]

[Variables]
  [pliquid]
  []
  [h]
  []
[]

[ICs]
  [p]
    type = FunctionIC
    variable = pliquid
    function = '2.0e6 + 2.0e4 * x - 1.5e4 * y + 5.0e3 * x * y'
  []
  # liquid (x = 0), two-phase (x = 1, 2) and steam (x = 3) nodes at about 2 MPa
  [h]
    type = FunctionIC
    variable = h
    function = '8.0e5 + 7.5e5 * x + 2.0e4 * y'
  []
[]

[Kernels]
  [mass_flux]
    type = PorousFlowAdvectiveFluxSmooth
    variable = pliquid
    fluid_component = 0
  []
  [heat_advection]
    type = PorousFlowHeatAdvectionSmooth
    variable = h
  []
  [heat_conduction]
    type = PorousFlowHeatConductionNodalT
    variable = h
  []
[]

[Materials]
  [fluid_state_qp]
    type = PorousFlowFluidStateSingleComponent
    porepressure = pliquid
    enthalpy = h
    temperature_unit = Kelvin
    capillary_pressure = pc
    fluid_state = water_vapor
    at_nodes = false
  []
  [fluid_state_nodal]
    type = PorousFlowFluidStateSingleComponent
    porepressure = pliquid
    enthalpy = h
    temperature_unit = Kelvin
    capillary_pressure = pc
    fluid_state = water_vapor
    at_nodes = true
  []
  [porosity_qp]
    type = PorousFlowPorosityConst
    porosity = 0.1
    at_nodes = false
  []
  [porosity_nodal]
    type = PorousFlowPorosityConst
    porosity = 0.1
    at_nodes = true
  []
  [permeability]
    type = PorousFlowPermeabilityConst
    permeability = '1e-12 0 0  0 2e-12 0  0 0 1e-12'
  []
  [relperm_liquid]
    type = PorousFlowRelativePermeabilityCorey
    phase = 0
    n = 2
    at_nodes = true
  []
  [relperm_gas]
    type = PorousFlowRelativePermeabilityCorey
    phase = 1
    n = 2
    at_nodes = true
  []
  [rock_energy]
    type = PorousFlowMatrixInternalEnergy
    density = 2500
    specific_heat_capacity = 1200
  []
  [thermal_conductivity]
    type = PorousFlowThermalConductivityIdeal
    dry_thermal_conductivity = '2.5 0 0  0 2.0 0  0 0 2.5'
    wet_thermal_conductivity = '3.0 0 0  0 2.5 0  0 0 3.0'
  []
[]

[Preconditioning]
  [smp]
    type = SMP
    full = true
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  dt = 1
  end_time = 1
[]
