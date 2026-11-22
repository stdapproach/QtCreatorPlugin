#pragma once

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>

namespace TstTargetFilter::Internal {

// Calls `callback` once on the next pass of the event loop, however often schedule() is called
// before that. The call is dropped if `context` is destroyed first.
class DeferredCall final
{
public:
    DeferredCall(QObject *context, std::function<void()> callback)
        : m_context(context)
        , m_callback(std::move(callback))
    {}

    void schedule()
    {
        if (m_scheduled || !m_context)
            return;
        m_scheduled = true;
        QTimer::singleShot(0, m_context.data(), [this] {
            m_scheduled = false;
            m_callback();
        });
    }

private:
    QPointer<QObject> m_context;
    std::function<void()> m_callback;
    bool m_scheduled = false;
};

} // namespace TstTargetFilter::Internal
