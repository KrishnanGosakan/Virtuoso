#include "spatial_tracker.h"
#include "simulator.h"
#include "config.hpp"

SpatialTrackerEntry::SpatialTrackerEntry(uint8_t num_supported_offsets)
{
    valid = false;
    offsets.resize(num_supported_offsets);
    ValidOffset.resize(num_supported_offsets);
    for (uint8_t index = 0; index < num_supported_offsets; index++)
    {
        ValidOffset[index] = false;
        offsets[index] = 0;
    }
}

SpatialTracker::SpatialTracker(String mmuName, core_id_t _core_id)
    :m_core_id(_core_id)
{
    m_num_entries = Sim()->getCfg()->getInt("perf_model/" + mmuName + "/hst/size");
    m_num_offsets = Sim()->getCfg()->getInt("perf_model/" + mmuName + "/hst/offsets");
    for (uint32_t index = 0; index < m_num_entries; ++index)
    {
        m_table[index] = new SpatialTrackerEntry(m_num_offsets);
    }
}

SpatialTracker::~SpatialTracker()
{
}