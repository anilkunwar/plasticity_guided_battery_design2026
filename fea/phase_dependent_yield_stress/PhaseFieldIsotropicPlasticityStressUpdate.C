#include "PhaseFieldIsotropicPlasticityStressUpdate.h"

registerMooseObject("YourAppNameApp", PhaseFieldIsotropicPlasticityStressUpdate);

InputParameters
PhaseFieldIsotropicPlasticityStressUpdate::validParams()
{
  InputParameters params = IsotropicPlasticityStressUpdate::validParams();
  params.addRequiredParam<MaterialPropertyName>(
      "yield_stress_property", "Material property defining the phase-dependent yield stress.");
  // Suppress the unused constant/function parameters from the parent class so users aren't confused
  params.suppressParameter<Real>("yield_stress");
  params.suppressParameter<FunctionName>("yield_stress_function");
  return params;
}

PhaseFieldIsotropicPlasticityStressUpdate::PhaseFieldIsotropicPlasticityStressUpdate(
    const InputParameters & parameters)
  : IsotropicPlasticityStressUpdate(parameters),
    _yield_stress_prop(getMaterialProperty<Real>("yield_stress_property"))
{
}

void
PhaseFieldIsotropicPlasticityStressUpdate::computeYieldStress(
    const RankFourTensor & /*elasticity_tensor*/)
{
  _yield_stress = _yield_stress_prop[_qp];
}

