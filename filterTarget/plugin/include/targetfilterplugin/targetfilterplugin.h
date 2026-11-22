#pragma once

#include <extensionsystem/iplugin.h>

namespace TstTargetFilter::Internal {

class SelectorIntegrator;

class TargetFilterPlugin final : public ExtensionSystem::IPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QtCreatorPlugin" FILE "TargetFilter.json")

public:
    TargetFilterPlugin() = default;
    ~TargetFilterPlugin() final = default;

    void initialize() final;
    void extensionsInitialized() final;

private:
    SelectorIntegrator *m_integrator = nullptr;
};

} // namespace TstTargetFilter::Internal
