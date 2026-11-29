#pragma once

#include <Game/AreaObj/AreaObj.hpp>
#include <Game/Util/Color.hpp>

namespace krp {
    class ScreenTintArea : public AreaObj {
    public:
        ScreenTintArea(int formType, const char* pName);

        virtual void init(const JMapInfoIter& rIter);
        virtual void movement();
        virtual void draw() const;
        virtual const char* getManagerName() const;

        f32 mCurrTime;
        f32 mFadeTime;
        Color8 mTintColor;
        bool mUseCameraPos;
    };
}; // namespace krp
