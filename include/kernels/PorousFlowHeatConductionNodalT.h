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

#pragma once

#include "Kernel.h"
#include "PorousFlowDictator.h"

/**
 * Kernel = grad(test) * thermal_conductivity * grad(T_h), where T_h is the finite-element
 * interpolant of the nodal temperatures. PorousFlowHeatConduction instead uses
 * grad(T) = dT/dp grad(p) + dT/dh grad(h) evaluated at the quadpoints, which jumps when a
 * quadpoint crosses a phase boundary of a pressure-enthalpy fluid state (dT/dh = 0 in the
 * two-phase region). The residual here depends only on the nodal temperatures, so it is
 * continuous whenever the nodal temperature is a continuous function of the variables.
 */
class PorousFlowHeatConductionNodalT : public Kernel
{
public:
  static InputParameters validParams();

  PorousFlowHeatConductionNodalT(const InputParameters & parameters);

protected:
  virtual Real computeQpResidual() override;
  virtual Real computeQpJacobian() override;
  virtual Real computeQpOffDiagJacobian(unsigned int jvar) override;

  /// Gradient at the current quadpoint of the interpolant of the nodal temperatures
  RealGradient gradT() const;

  /// PorousFlowDictator UserObject
  const PorousFlowDictator & _dictator;

  /// Thermal conductivity at the quadpoints
  const MaterialProperty<RealTensorValue> & _la;

  /// d(thermal conductivity at the quadpoints)/d(PorousFlow variable)
  const MaterialProperty<std::vector<RealTensorValue>> & _dla_dvar;

  /// Temperature at the nodes
  const MaterialProperty<Real> & _temperature_nodal;

  /// d(temperature at the nodes)/d(PorousFlow variable)
  const MaterialProperty<std::vector<Real>> & _dtemperature_nodal_dvar;
};
