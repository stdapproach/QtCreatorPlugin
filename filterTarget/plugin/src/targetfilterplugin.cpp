#include <targetfilterplugin/targetfilterplugin.h>

#include <targetfilterplugin/selectorintegrator.h>

namespace TstTargetFilter::Internal {

void TargetFilterPlugin::initialize()
{
    m_integrator = new SelectorIntegrator(this);
}

void TargetFilterPlugin::extensionsInitialized()
{
    m_integrator->start();
}

} // namespace TstTargetFilter::Internal
