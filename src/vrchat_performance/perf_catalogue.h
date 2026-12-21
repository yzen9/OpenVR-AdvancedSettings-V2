#pragma once
#include "perf_types.h"

namespace vrchat_performance
{
// Every setting of the module for this machine. powerScheme is the power plan
// that receives the processor, USB and PCI Express values.
// optionsFile holds the choices of the module itself.
QVector<Setting> buildCatalogue( const Detection& machine,
                                 const Options& options,
                                 const QString& powerScheme,
                                 const QString& optionsFile );

// GUID of the Ultimate Performance plan once the module has run.
QString ultimatePlanGuid( const Detection& machine );
// Ids of a preset, in catalogue order.
QStringList presetIds( const QVector<Setting>& catalogue, bool maximum );
// Largest cache the VRChat drive can hold.
int maxCacheSizeGb( const Detection& machine );
} // namespace vrchat_performance
