# Superheated steam pushed up into a 1D vertical column of liquid water just below the
# boiling point. The steam front crosses the saturated-liquid and saturated-vapor enthalpies
# (hl, hv) at several nodes, so the column holds liquid, two-phase and gas regions.
#
# Uses PorousFlowWaterVaporConsistent, smoothly-upwinded advection and conduction from the
# nodal temperatures, with linear relative permeability (liquid residual saturation 0.3).
# The x axis points up (gravity = -9.81 in x).

[Mesh]
  [gen]
    type = GeneratedMeshGenerator
    dim = 1
    nx = 20
    xmax = 10
  []
[]

[GlobalParams]
  PorousFlowDictator = dictator
  gravity = '-9.81 0 0'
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
    initial_condition = 480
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
  # hydrostatic liquid pressure, 2 MPa at the top (rho ~ 860 kg/m^3 at 480 K)
  [hydrostatic]
    type = ParsedFunction
    expression = '2.0e6 + 860 * 9.81 * (10 - x)'
  []
  # bottom enthalpy ramped from the initial liquid value to 3 MJ/kg over 2e4 s
  [h_bottom]
    type = PiecewiseLinear
    x = '0 2e4'
    y = '8.83496e5 3.0e6'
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
  # steam (enthalpy ramped to 3 MJ/kg) enters at the bottom. 2.1844e6 Pa is the initial
  # hydrostatic pressure there (2.0844e6 Pa) plus a 0.1 MPa overpressure
  [p_bottom]
    type = DirichletBC
    variable = pliquid
    boundary = left
    value = 2.1844e6
  []
  [h_bottom]
    type = FunctionDirichletBC
    variable = h
    boundary = left
    function = h_bottom
  []
  # the top holds the initial liquid state, so that fluid leaving there carries its energy out.
  # 8.83465e5 J/kg is the initial enthalpy of the top node, h(2 MPa, 480 K)
  [p_top]
    type = DirichletBC
    variable = pliquid
    boundary = right
    value = 2.0e6
  []
  [h_top]
    type = DirichletBC
    variable = h
    boundary = right
    value = 8.83465e5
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
  nl_abs_tol = 1e-9
  nl_rel_tol = 1e-8
  nl_max_its = 25
  end_time = 2e5
  # dt depends only on time, so that the results do not depend on Newton iteration counts
  # (which round-off changes on restart or in parallel). It starts small because the
  # overpressure is applied at t = 0, and stays at 800 s while the boundary enthalpy ramps up
  [TimeStepper]
    type = FunctionDT
    time_t = '0 1500 1.2e4 2e4'
    time_dt = '100 800 800 5000'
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
  [T_max]
    type = ElementExtremeValue
    variable = temperature
    execute_on = 'initial timestep_end'
  []
  [h_x2]
    type = PointValue
    variable = h
    point = '2 0 0'
    execute_on = 'initial timestep_end'
  []
  [h_x4]
    type = PointValue
    variable = h
    point = '4 0 0'
    execute_on = 'initial timestep_end'
  []
  [sg_max]
    type = ElementExtremeValue
    variable = sat_gas
    execute_on = 'initial timestep_end'
  []
[]

[Outputs]
  csv = true
  perf_graph = false
[]
