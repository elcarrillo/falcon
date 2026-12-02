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

#include "PorousFlowAdvectiveFluxSmooth.h"

registerMooseObject("FalconApp", PorousFlowAdvectiveFluxSmooth);

InputParameters
PorousFlowAdvectiveFluxSmooth::validParams()
{
  InputParameters params = PorousFlowSmoothUpwind<PorousFlowAdvectiveFlux>::validParams();
  params.addClassDescription("Advective flux of the component given by fluid_component, with "
                             "smooth, mass-conserving upwinding of the mobility");
  return params;
}

PorousFlowAdvectiveFluxSmooth::PorousFlowAdvectiveFluxSmooth(const InputParameters & parameters)
  : PorousFlowSmoothUpwind<PorousFlowAdvectiveFlux>(parameters)
{
}
