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

#include "PorousFlowHeatAdvectionSmooth.h"

registerMooseObject("FalconApp", PorousFlowHeatAdvectionSmooth);

InputParameters
PorousFlowHeatAdvectionSmooth::validParams()
{
  InputParameters params = PorousFlowSmoothUpwind<PorousFlowHeatAdvection>::validParams();
  params.addClassDescription(
      "Heat flux advected by the fluid, with smooth, mass-conserving upwinding of the mobility");
  return params;
}

PorousFlowHeatAdvectionSmooth::PorousFlowHeatAdvectionSmooth(const InputParameters & parameters)
  : PorousFlowSmoothUpwind<PorousFlowHeatAdvection>(parameters)
{
}
