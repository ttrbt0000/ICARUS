#pragma once

#include "../../World/Aircraft/Aircraft.h"
#include "../../Config/FlightTuning.h"
#include "../../../Framework/Graphics/Model/Model.h"

// Shared visual helpers for the current aircraft model.
namespace AircraftRender
{
    inline bool LoadModel(Model& model, ID3D11Device* device)
    {
        return model.Load(
            device,
            "Assets/Models/fa_n26_le/fa_n26_le.fbx",
            true,
            "Assets/Models/fa_n26_le/Textures/LOD0/0_Main/FA_N26_LOD0_Camo_1.png"
        );
    }

    inline DirectX::SimpleMath::Matrix CreateModelCorrection(Model& model)
    {
        using DirectX::SimpleMath::Matrix;

        return Matrix::CreateTranslation(-model.GetCenter())
            * Matrix::CreateScale(
                model.GetRecommendedScale()
                * FlightTuning::Aircraft::ModelScale
            )
            * Matrix::CreateRotationY(
                DirectX::XMConvertToRadians(-180.0f)
            );
    }

    inline DirectX::SimpleMath::Matrix CreateWorldMatrix(
        const DirectX::SimpleMath::Matrix& modelCorrection,
        const Aircraft& aircraft
    )
    {
        using DirectX::SimpleMath::Matrix;

        return modelCorrection
            * Matrix::CreateFromQuaternion(aircraft.GetRotation())
            * Matrix::CreateTranslation(aircraft.GetPosition());
    }
}
