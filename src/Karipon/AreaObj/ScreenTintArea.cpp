#include "Karipon/AreaObj/ScreenTintArea.hpp"
#include <Game/AreaObj/AreaObj.hpp>
#include <Game/Scene/SceneFunction.hpp>
#include <Game/Util/CameraUtil.hpp>
#include <Game/Util/DrawUtil.hpp>
#include <Game/Util/MathUtil.hpp>
#include <Game/Util/ObjUtil.hpp>
#include <Game/Util/PlayerUtil.hpp>

namespace {
    Color8 getDefaultColor(krp::ScreenTintArea::BlendMode mode) {
        switch (mode) {
        case krp::ScreenTintArea::BlendMode_Mult:
            return Color8(255, 255, 255, 255);
        default:
            return Color8(0, 0, 0, 0);
        }
    }
}; // namespace

namespace krp {
    ScreenTintArea::ScreenTintArea(int formType, const char* pName)
        : AreaObj(formType, pName), mCurrTime(), mFadeTime(15.0f), mBlendMode(BlendMode_Mult), mTintColor(), mFadeColor(), mUseCameraPos() {}

    void ScreenTintArea::init(const JMapInfoIter& rIter) {
        AreaObj::init(rIter);

        if (mObjArg6 != -1) {
            mBlendMode = static_cast< BlendMode >(mObjArg6);
        }

        mFadeColor = mTintColor = getDefaultColor(mBlendMode);

        if (mObjArg0 != -1) {
            mTintColor.r = mObjArg0 & 0xFF;
        }

        if (mObjArg1 != -1) {
            mTintColor.g = mObjArg1 & 0xFF;
        }

        if (mObjArg2 != -1) {
            mTintColor.b = mObjArg2 & 0xFF;
        }

        if (mObjArg3 != -1) {
            mTintColor.a = mObjArg3 & 0xFF;
        }

        if (mObjArg4 != -1) {
            mFadeTime = static_cast< f32 >(mObjArg4);
        }

        mUseCameraPos = mObjArg5 != -1;
        MR::connectToScene(this, MR::MovementType_AreaObj, MR::CalcAnimType_None, MR::DrawBufferType_None, MR::DrawType_CometScreenFilter);
    }

    void ScreenTintArea::movement() {
        TVec3f pos = mUseCameraPos ? MR::getCamPos() : *MR::getPlayerPos();

        if ((!isValidSwitchA() || isOnSwitchA()) && isInVolume(pos)) {
            mCurrTime = MR::min(mCurrTime + 1.0f, mFadeTime);
        } else {
            mCurrTime = MR::max(mCurrTime - 1.0f, 0);
        }
    }

    void ScreenTintArea::draw() const {
        if (mCurrTime == 0) {
            return;
        }

        switch (mBlendMode) {
        case BlendMode_Mult:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTCLR, GX_BL_ZERO, GX_LO_CLEAR);
            break;
        case BlendMode_Add:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
            break;
        case BlendMode_Sub:
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
            break;
        case BlendMode_Screen:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_INVSRCCLR, GX_LO_CLEAR);
            break;
        default:
            break;
        }

        GXSetColorUpdate(GX_TRUE);

        f32 t = mCurrTime / mFadeTime;

        GXColor tintColor;
        tintColor.r = MR::lerp(mFadeColor.r, mTintColor.r, t);
        tintColor.g = MR::lerp(mFadeColor.g, mTintColor.g, t);
        tintColor.b = MR::lerp(mFadeColor.b, mTintColor.b, t);
        tintColor.a = MR::lerp(mFadeColor.a, mTintColor.a, t);
        MR::fillScreen(tintColor);
    }

    const char* ScreenTintArea::getManagerName() const {
        return "ScreenTintArea";
    }
}; // namespace krp
