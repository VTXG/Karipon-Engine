#include "Karipon/AreaObj/ScreenTintArea.hpp"
#include <Game/AreaObj/AreaObj.hpp>
#include <Game/Scene/SceneFunction.hpp>
#include <Game/Util/CameraUtil.hpp>
#include <Game/Util/DrawUtil.hpp>
#include <Game/Util/MathUtil.hpp>
#include <Game/Util/ObjUtil.hpp>
#include <Game/Util/PlayerUtil.hpp>

namespace {
    const Color8 cDefaultTintColor(255, 255, 255, 255);
};

namespace krp {
    ScreenTintArea::ScreenTintArea(int formType, const char* pName)
        : AreaObj(formType, pName), mCurrTime(), mFadeTime(15.0f), mTintColor(cDefaultTintColor), mUseCameraPos(false) {}

    void ScreenTintArea::init(const JMapInfoIter& rIter) {
        AreaObj::init(rIter);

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

        GXSetColorUpdate(GX_TRUE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTCLR, GX_BL_ZERO, GX_LO_CLEAR);

        f32 t = mCurrTime / mFadeTime;

        GXColor tintColor;
        tintColor.r = MR::lerp(cDefaultTintColor.r, mTintColor.r, t);
        tintColor.g = MR::lerp(cDefaultTintColor.g, mTintColor.g, t);
        tintColor.b = MR::lerp(cDefaultTintColor.b, mTintColor.b, t);
        tintColor.a = MR::lerp(cDefaultTintColor.a, mTintColor.a, t);
        MR::fillScreen(tintColor);
    }

    const char* ScreenTintArea::getManagerName() const {
        return "ScreenTintArea";
    }
}; // namespace krp
