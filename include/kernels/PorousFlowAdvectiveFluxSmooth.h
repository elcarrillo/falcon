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
#include "PorousFlowAdvectiveFlux.h"

/// PorousFlowAdvectiveFlux with smooth upwinding, see PorousFlowSmoothUpwind
class PorousFlowAdvectiveFluxSmooth : public PorousFlowSmoothUpwind<PorousFlowAdvectiveFlux>
{
public:
  static InputParameters validParams();

  PorousFlowAdvectiveFluxSmooth(const InputParameters & parameters);
};
