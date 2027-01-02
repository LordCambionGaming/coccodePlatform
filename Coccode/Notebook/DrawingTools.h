#pragma once
#include "Notebook.h"

// Strumenti da usare col mouse. Ognuno lavora su una pagina in
// coordinate locali e ritorna true se l'ha modificata.
namespace notebook
{
    constexpr float ERASER_RADIUS = 14.0f;

    class Tool
    {
    public:
        virtual ~Tool() = default;
        virtual bool press(Page& page, float x, float y) = 0;
        virtual bool drag(Page& page, float x, float y) = 0;
        virtual void release() = 0;
    };

    class PenTool : public Tool
    {
    public:
        int color = 0;
        bool press(Page& page, float x, float y) override;
        bool drag(Page& page, float x, float y) override;
        void release() override { _drawing = false; }

    private:
        bool _drawing = false;
        float _x = 0, _y = 0;
    };

    // Cancella i tratti (anche a meta') e le lettere che tocca.
    class EraserTool : public Tool
    {
    public:
        bool press(Page& page, float x, float y) override;
        bool drag(Page& page, float x, float y) override;
        void release() override { _erasing = false; }

    private:
        static bool eraseAt(Page& page, float x, float y);
        bool _erasing = false;
        float _x = 0, _y = 0;
    };
}
