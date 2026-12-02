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

#include "PorousFlowSmoothUpwind.h"
#include "PorousFlowHeatAdvection.h"

/// PorousFlowHeatAdvection with smooth upwinding, see PorousFlowSmoothUpwind
class PorousFlowHeatAdvectionSmooth : public PorousFlowSmoothUpwind<PorousFlowHeatAdvection>
{
public:
  static InputParameters validParams();

  PorousFlowHeatAdvectionSmooth(const InputParameters & parameters);
};
