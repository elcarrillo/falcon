/****************************************************************/
/*             DO NOT MODIFY OR REMOVE THIS HEADER              */
/*          FALCON - Fracturing And Liquid CONvection           */
/*                                                              */
/*       (c)     2012 Battelle Energy Alliance, LLC             */
/*                   ALL RIGHTS RESERVED                        */
/*                                                              */
/*          Prepared by Battelle Energy Alliance, LLC           */
/*            Under Contract No. DE-AC07-05ID14517              */
/*            With the U. S. Department of Energy               */
/*                                                              */
/*            See COPYRIGHT for full restrictions               */
/****************************************************************/

#include "PorousFlowHeatConductionNodalT.h"

#include "MooseVariable.h"

registerMooseObject("FalconApp", PorousFlowHeatConductionNodalT);

InputParameters
PorousFlowHeatConductionNodalT::validParams()
{
  InputParameters params = Kernel::validParams();
  params.addRequiredParam<UserObjectName>(
      "PorousFlowDictator", "The UserObject that holds the list of PorousFlow variable names");
  params.addClassDescription("Heat conduction in the Porous Flow module, using the gradient of "
                             "the finite-element interpolant of the nodal temperatures");
  return params;
}

PorousFlowHeatConductionNodalT::PorousFlowHeatConductionNodalT(const InputParameters & parameters)
  : Kernel(parameters),
    _dictator(getUserObject<PorousFlowDictator>("PorousFlowDictator")),
    _la(getMaterialProperty<RealTensorValue>("PorousFlow_thermal_conductivity_qp")),
    _dla_dvar(getMaterialProperty<std::vector<RealTensorValue>>(
        "dPorousFlow_thermal_conductivity_qp_dvar")),
    _temperature_nodal(getMaterialProperty<Real>("PorousFlow_temperature_nodal")),
    _dtemperature_nodal_dvar(
        getMaterialProperty<std::vector<Real>>("dPorousFlow_temperature_nodal_dvar"))
{
}

RealGradient
PorousFlowHeatConductionNodalT::gradT() const
{
  RealGradient grad_t;
  for (unsigned int k = 0; k < _test.size(); ++k)
    grad_t += _temperature_nodal[k] * _grad_test[k][_qp];
  return grad_t;
}

Real
PorousFlowHeatConductionNodalT::computeQpResidual()
{
  return _grad_test[_i][_qp] * (_la[_qp] * gradT());
}

Real
PorousFlowHeatConductionNodalT::computeQpJacobian()
{
  return computeQpOffDiagJacobian(_var.number());
}

Real
PorousFlowHeatConductionNodalT::computeQpOffDiagJacobian(unsigned int jvar)
{
  if (_dictator.notPorousFlowVariable(jvar))
    return 0.0;

  // The PorousFlow variable index corresponding to the variable number jvar
  const unsigned int pvar = _dictator.porousFlowVariableNum(jvar);

  // The nodal temperature at node _j depends only on the variables at node _j
  return _grad_test[_i][_qp] * (_dla_dvar[_qp][pvar] * gradT() * _phi[_j][_qp] +
                                _la[_qp] * _grad_phi[_j][_qp] * _dtemperature_nodal_dvar[_j][pvar]);
}
