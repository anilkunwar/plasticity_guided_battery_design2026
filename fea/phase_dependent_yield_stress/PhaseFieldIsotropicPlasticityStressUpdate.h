#pragma once

#include "IsotropicPlasticityStressUpdate.h"

class PhaseFieldIsotropicPlasticityStressUpdate : public IsotropicPlasticityStressUpdate
{
public:
  static InputParameters validParams();
  PhaseFieldIsotropicPlasticityStressUpdate(const InputParameters & parameters);

protected:
  virtual void computeYieldStress(const RankFourTensor & elasticity_tensor) override;

  const MaterialProperty<Real> & _yield_stress_prop;
};

