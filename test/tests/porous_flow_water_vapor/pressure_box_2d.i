# Depressurization of a 300 m x 300 m box of hot liquid water. The top pressure is lowered
# from 3 MPa to 0.5 MPa over 1e6 s at a fixed top enthalpy, so the water flashes to steam from
# the top down (the saturation pressure at the initial 500 K is about 2.64 MPa).
#
# Uses PorousFlowWaterVaporConsistent, smoothly-upwinded advection and conduction from the
# nodal temperatures, with linear relative permeability (liquid residual saturation 0.3).

[Mesh]
  [gen]
    type = GeneratedMeshGenerator
    dim = 2
    nx = 10
    ny = 10
    xmax = 300
    ymax = 300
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

[AuxVariables]
  [T_ic]
    initial_condition = 500
  []
  [temperature]
    order = CONSTANT
    family = MONOMIAL
  []
  [sat_gas]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [temperature]
    type = PorousFlowPropertyAux
    variable = temperature
    property = temperature
    execute_on = 'initial timestep_end'
  []
  [sat_gas]
    type = PorousFlowPropertyAux
    variable = sat_gas
    property = saturation
    phase = 1
    execute_on = 'initial timestep_end'
  []
[]

[Functions]
  # hydrostatic liquid pressure, 3 MPa at the top (rho = 831.66 kg/m^3 at 500 K and 3 MPa)
  [hydrostatic]
    type = ParsedFunction
    expression = '3.0e6 + 831.66 * 9.81 * (300 - y)'
  []
  [top_pressure]
    type = PiecewiseLinear
    x = '0 1e6'
    y = '3.0e6 0.5e6'
  []
[]

[ICs]
  [p]
    type = FunctionIC
    variable = pliquid
    function = hydrostatic
  []
  [h]
    type = PorousFlowFluidPropertyIC
    variable = h
    porepressure = pliquid
    temperature = T_ic
    temperature_unit = Kelvin
    property = enthalpy
    fp = water
  []
[]

[BCs]
  [p_top]
    type = FunctionDirichletBC
    variable = pliquid
    boundary = top
    function = top_pressure
  []
  # 9.75542239e5 J/kg = h(3 MPa, 500 K): the top enthalpy stays at its initial value while
  # the pressure falls (isenthalpic flashing)
  [h_top]
    type = DirichletBC
    variable = h
    boundary = top
    value = 9.75542239e5
  []
[]

[Kernels]
  [mass_dot]
    type = PorousFlowMassTimeDerivative
    variable = pliquid
    fluid_component = 0
  []
  [mass_flux]
    type = PorousFlowAdvectiveFluxSmooth
    variable = pliquid
    fluid_component = 0
  []
  [energy_dot]
    type = PorousFlowEnergyTimeDerivative
    variable = h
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
    permeability = '1e-12 0 0  0 1e-12 0  0 0 1e-12'
  []
  [relperm_liquid]
    type = PorousFlowRelativePermeabilityCorey
    phase = 0
    n = 1
    s_res = 0.3
    sum_s_res = 0.3
    at_nodes = true
  []
  [relperm_gas]
    type = PorousFlowRelativePermeabilityCorey
    phase = 1
    n = 1
    s_res = 0
    sum_s_res = 0.3
    at_nodes = true
  []
  [rock_energy]
    type = PorousFlowMatrixInternalEnergy
    density = 2500
    specific_heat_capacity = 1200
  []
  [thermal_conductivity]
    type = PorousFlowThermalConductivityIdeal
    dry_thermal_conductivity = '2.5 0 0  0 2.5 0  0 0 2.5'
  []
[]

[Preconditioning]
  [smp]
    type = SMP
    full = true
    petsc_options_iname = '-pc_type'
    petsc_options_value = 'lu'
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  # backtracking (bt) cuts every Newton step short when a row of nodes is about to dry out;
  # l2 does not
  line_search = l2
  automatic_scaling = true
  off_diagonals_in_auto_scaling = true
  compute_scaling_once = false
  # above the residual floor of this problem (about 1e-8)
  nl_abs_tol = 1e-7
  nl_max_its = 50
  end_time = 5e5
  # fixed times (dt doubling from 1000 s up to 1e5 s), so that the results do not depend on
  # Newton iteration counts, which round-off changes on other platforms, on restart or in
  # parallel
  [TimeStepper]
    type = TimeSequenceStepper
    time_sequence = '1000 3000 7000 15000 31000 63000 127000 227000 327000 427000 500000'
  []
[]

[Postprocessors]
  [liquid_mass]
    type = PorousFlowFluidMass
    phase = 0
    execute_on = 'initial timestep_end'
  []
  [gas_mass]
    type = PorousFlowFluidMass
    phase = 1
    execute_on = 'initial timestep_end'
  []
  [T_min]
    type = ElementExtremeValue
    variable = temperature
    value_type = min
    execute_on = 'initial timestep_end'
  []
  [sg_max]
    type = ElementExtremeValue
    variable = sat_gas
    execute_on = 'initial timestep_end'
  []
  [p_min]
    type = NodalExtremeValue
    variable = pliquid
    value_type = min
    execute_on = 'initial timestep_end'
  []
[]

[Outputs]
  csv = true
  perf_graph = false
[]
