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

#include "PorousFlowDarcyBase.h"
#include "MooseVariable.h"
#include "SystemBase.h"

#include "libmesh/quadrature.h"

/**
 * Smoothly-upwinded version of a PorousFlowDarcyBase kernel (PorousFlowAdvectiveFlux,
 * PorousFlowHeatAdvection).
 *
 * Full upwinding switches the mobility of node n between its own value (outflow, proto-flux
 * q_n >= 0) and the mass-conserving share of the upwind outflow (inflow, q_n < 0). The residual
 * then has a kink at q_n = 0, and Newton can flip-flop a node between upwind and downwind on
 * successive iterations (counter-current flow at a condensation front, for example). The
 * full_upwind_threshold fallback of PorousFlowDarcyBase reacts to that by changing the flux
 * formula part way through a nonlinear solve, which makes the line search fail.
 *
 * Here node n is split smoothly into an outflow part w_n q_n and an inflow part (1 - w_n) q_n,
 * with w_n = s(q_n / eps), s a C1 smoothstep from 0 (q_n <= -eps) to 1 (q_n >= eps), and
 * eps = upwind_smoothing * sqrt(sum_k q_k^2):
 *   out    = sum_n w_n m_n q_n
 *   in     = -sum_n (1 - w_n) q_n
 *   flux_n = w_n m_n q_n + (1 - w_n) q_n out / in
 * The scheme conserves mass in each element (sum_n flux_n = 0), is identical to full
 * upwinding when every |q_n| >= eps, and is C1 in the proto-fluxes. The upwind-downwind swap
 * fallback is not used. upwind_smoothing = 0 recovers the base kernel exactly.
 */
template <class Base>
class PorousFlowSmoothUpwind : public Base
{
public:
  static InputParameters validParams()
  {
    InputParameters params = Base::validParams();
    params.addRangeCheckedParam<Real>(
        "upwind_smoothing",
        0.05,
        "upwind_smoothing >= 0 & upwind_smoothing <= 0.05",
        "Relative width of the smooth upwind-downwind transition, as a fraction of the "
        "magnitude of the nodal Darcy fluxes in the element. 0 recovers full upwinding with "
        "the full_upwind_threshold fallback");
    return params;
  }

  PorousFlowSmoothUpwind(const InputParameters & parameters)
    : Base(parameters), _delta(this->template getParam<Real>("upwind_smoothing"))
  {
  }

protected:
  using JacRes = typename Base::JacRes;

  virtual void computeResidual() override
  {
    if (_delta == 0.0)
      Base::computeResidual();
    else
      computeSmooth(JacRes::CALCULATE_RESIDUAL, 0);
  }

  virtual void computeJacobian() override
  {
    if (_delta == 0.0)
      Base::computeJacobian();
    else
      computeSmooth(JacRes::CALCULATE_JACOBIAN, this->_var.number());
  }

  virtual void computeOffDiagJacobian(unsigned int jvar) override
  {
    if (_delta == 0.0)
      Base::computeOffDiagJacobian(jvar);
    else
      computeSmooth(JacRes::CALCULATE_JACOBIAN, jvar);
  }

  /// As PorousFlowDarcyBase::computeResidualOrJacobian, with smoothUpwind and no fallback
  void computeSmooth(JacRes res_or_jac, unsigned int jvar)
  {
    const bool jac = (res_or_jac == JacRes::CALCULATE_JACOBIAN);
    if (jac && this->_dictator.notPorousFlowVariable(jvar))
      return;

    const unsigned int pvar = jac ? this->_dictator.porousFlowVariableNum(jvar) : 0;

    this->prepareMatrixTag(this->_assembly, this->_var.number(), jvar);
    if ((this->_local_ke.n() == 0) && jac)
      return;

    const unsigned int num_nodes = this->_test.size();

    // Darcy fluxes without the mobility
    for (unsigned int ph = 0; ph < this->_num_phases; ++ph)
    {
      this->_proto_flux[ph].assign(num_nodes, 0);
      for (this->_qp = 0; this->_qp < this->_qrule->n_points(); this->_qp++)
        for (this->_i = 0; this->_i < num_nodes; ++this->_i)
          this->_proto_flux[ph][this->_i] +=
              this->_JxW[this->_qp] * this->_coord[this->_qp] * this->darcyQp(ph);
    }

    // and their derivatives
    if (jac)
      for (unsigned int ph = 0; ph < this->_num_phases; ++ph)
      {
        this->_jacobian[ph].resize(this->_local_ke.m());
        for (this->_i = 0; this->_i < this->_test.size(); this->_i++)
        {
          this->_jacobian[ph][this->_i].assign(this->_local_ke.n(), 0.0);
          for (this->_j = 0; this->_j < this->_phi.size(); this->_j++)
            for (this->_qp = 0; this->_qp < this->_qrule->n_points(); this->_qp++)
              this->_jacobian[ph][this->_i][this->_j] +=
                  this->_JxW[this->_qp] * this->_coord[this->_qp] * this->darcyQpJacobian(jvar, ph);
        }
      }

    for (unsigned int ph = 0; ph < this->_num_phases; ++ph)
      smoothUpwind(res_or_jac, ph, pvar);

    if (!jac)
    {
      this->prepareVectorTag(this->_assembly, this->_var.number());
      for (this->_i = 0; this->_i < this->_test.size(); this->_i++)
        for (unsigned int ph = 0; ph < this->_num_phases; ++ph)
          this->_local_re(this->_i) += this->_proto_flux[ph][this->_i];
      this->accumulateTaggedLocalResidual();

      if (this->_has_save_in)
        for (unsigned int i = 0; i < this->_save_in.size(); i++)
          this->_save_in[i]->sys().solution().add_vector(this->_local_re,
                                                         this->_save_in[i]->dofIndices());
    }
    else
    {
      for (this->_i = 0; this->_i < this->_test.size(); this->_i++)
        for (this->_j = 0; this->_j < this->_phi.size(); this->_j++)
          for (unsigned int ph = 0; ph < this->_num_phases; ++ph)
            this->_local_ke(this->_i, this->_j) += this->_jacobian[ph][this->_i][this->_j];
      this->accumulateTaggedLocalMatrix();

      if (this->_has_diag_save_in && jvar == this->_var.number())
      {
        const unsigned int rows = this->_local_ke.m();
        DenseVector<Number> diag(rows);
        for (unsigned int i = 0; i < rows; i++)
          diag(i) = this->_local_ke(i, i);
        for (unsigned int i = 0; i < this->_diag_save_in.size(); i++)
          this->_diag_save_in[i]->sys().solution().add_vector(diag,
                                                              this->_diag_save_in[i]->dofIndices());
      }
    }
  }

  /// C1 smoothstep from 0 at x = -1 to 1 at x = 1
  static Real smoothstep(Real x)
  {
    if (x <= -1.0)
      return 0.0;
    if (x >= 1.0)
      return 1.0;
    const Real t = 0.5 * (x + 1.0);
    return t * t * (3.0 - 2.0 * t);
  }

  /// derivative of smoothstep wrt x
  static Real dsmoothstep(Real x)
  {
    if (x <= -1.0 || x >= 1.0)
      return 0.0;
    const Real t = 0.5 * (x + 1.0);
    return 3.0 * t * (1.0 - t);
  }

  /// Smooth replacement of PorousFlowDarcyBase::fullyUpwind for phase ph
  void smoothUpwind(JacRes res_or_jac, unsigned int ph, unsigned int pvar)
  {
    const bool jac = (res_or_jac == JacRes::CALCULATE_JACOBIAN);
    const unsigned int nn = this->_test.size();
    const unsigned int nj = jac ? this->_phi.size() : 0;
    std::vector<Real> & q = this->_proto_flux[ph];

    Real sumsq = 0.0;
    for (unsigned int n = 0; n < nn; ++n)
      sumsq += q[n] * q[n];
    const Real norm = std::sqrt(sumsq);
    if (norm == 0.0)
    {
      this->fullyUpwind(res_or_jac, ph, pvar);
      return;
    }

    const Real eps = _delta * norm;
    std::vector<Real> w(nn), dw_dx(nn), m(nn);
    Real out = 0.0;
    Real in = 0.0;
    for (unsigned int n = 0; n < nn; ++n)
    {
      w[n] = smoothstep(q[n] / eps);
      dw_dx[n] = dsmoothstep(q[n] / eps);
      m[n] = this->mobility(n, ph);
      out += w[n] * m[n] * q[n];
      in -= (1.0 - w[n]) * q[n];
    }

    // in > 0 whenever upwind_smoothing <= 0.05 and some node has inflow; otherwise there is no
    // flow to distribute and full upwinding is used
    if (!(in > 0.0))
    {
      this->fullyUpwind(res_or_jac, ph, pvar);
      return;
    }
    const Real r = out / in;

    if (jac)
    {
      std::vector<std::vector<Real>> & J = this->_jacobian[ph];

      // derivative of the smoothing width
      std::vector<Real> deps(nj, 0.0);
      for (unsigned int j = 0; j < nj; ++j)
      {
        Real s = 0.0;
        for (unsigned int k = 0; k < nn; ++k)
          s += q[k] * J[k][j];
        deps[j] = _delta * s / norm;
      }

      // derivatives of the weights and of the mobility (which depends only on its own node)
      std::vector<std::vector<Real>> dw(nn, std::vector<Real>(nj, 0.0));
      std::vector<Real> dmob(nn, 0.0);
      for (unsigned int n = 0; n < nn; ++n)
      {
        dmob[n] = this->dmobility(n, ph, pvar);
        for (unsigned int j = 0; j < nj; ++j)
          dw[n][j] = dw_dx[n] * (J[n][j] / eps - q[n] * deps[j] / (eps * eps));
      }
      const bool own_node = (this->_test.size() == this->_phi.size());

      std::vector<Real> dout(nj, 0.0), din(nj, 0.0);
      for (unsigned int n = 0; n < nn; ++n)
        for (unsigned int j = 0; j < nj; ++j)
        {
          const Real dm = (own_node && j == n) ? dmob[n] : 0.0;
          dout[j] += dw[n][j] * m[n] * q[n] + w[n] * dm * q[n] + w[n] * m[n] * J[n][j];
          din[j] += dw[n][j] * q[n] - (1.0 - w[n]) * J[n][j];
        }

      std::vector<std::vector<Real>> Jnew(nn, std::vector<Real>(nj, 0.0));
      for (unsigned int n = 0; n < nn; ++n)
        for (unsigned int j = 0; j < nj; ++j)
        {
          const Real dm = (own_node && j == n) ? dmob[n] : 0.0;
          const Real dr = dout[j] / in - out * din[j] / (in * in);
          Jnew[n][j] = dw[n][j] * m[n] * q[n] + w[n] * dm * q[n] + w[n] * m[n] * J[n][j] -
                       dw[n][j] * q[n] * r + (1.0 - w[n]) * J[n][j] * r + (1.0 - w[n]) * q[n] * dr;
        }
      for (unsigned int n = 0; n < nn; ++n)
        for (unsigned int j = 0; j < nj; ++j)
          J[n][j] = Jnew[n][j];
    }

    for (unsigned int n = 0; n < nn; ++n)
      q[n] = w[n] * m[n] * q[n] + (1.0 - w[n]) * q[n] * r;
  }

  /// Relative width of the smooth upwind-downwind transition
  const Real _delta;
};
