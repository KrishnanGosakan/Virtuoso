#include "spatial_tracker.h"
#include "simulator.h"
#include "config.hpp"

SpatialTrackerEntry::SpatialTrackerEntry(uint8_t num_supported_offsets)
{
    valid = false;
    m_num_offsets = num_supported_offsets;
    m_valid_offsets = 0;
    offsets.resize(num_supported_offsets);
    ValidOffset.resize(num_supported_offsets);
    for (uint8_t index = 0; index < num_supported_offsets; index++)
    {
        ValidOffset[index] = false;
        offsets[index] = 0;
    }
    m_confidence = 0;
}

void SpatialTrackerEntry::reset_offsets()
{
    for (uint8_t index = 0; index < m_num_offsets; index++)
    {
        ValidOffset[index] = false;
        offsets[index] = 0;
    }
    m_valid_offsets = 0;
}

uint8_t SpatialTrackerEntry::valid_offset_count()
{
    return m_valid_offsets;
}

bool SpatialTrackerEntry::is_offsets_full()
{
    return m_valid_offsets == m_num_offsets;
}

bool SpatialTrackerEntry::is_offsets_empty()
{
    return m_valid_offsets == 0;
}

int8_t SpatialTrackerEntry::test_offset(uint8_t offset)
{
    int8_t found_offset = -1;
    for (uint8_t index = 0; index < m_num_offsets; index++)
    {
        if (ValidOffset[index] && offsets[index] == offset)
        {
            found_offset = index;
            break;
        }
    }
    return found_offset;
}

int8_t SpatialTrackerEntry::get_any_offset()
{
    int8_t return_offset = -1;
    for (uint8_t index = 0; index < m_num_offsets; index++)
    {
        if (ValidOffset[index])
        {
            return_offset = offsets[index];
            break;
        }
    }
    return return_offset;
}

void SpatialTrackerEntry::add_offset(uint8_t offset)
{
    if (test_offset(offset) == -1)
    {
        for (uint8_t index = 0; index < m_num_offsets; index++)
        {
            if (!ValidOffset[index])
            {
                ValidOffset[index] = true;
                offsets[index] = offset;
                m_valid_offsets++;
                m_confidence++;
                break;
            }
        }
    }
}

void SpatialTrackerEntry::remove_offset(uint8_t offset)
{
    int8_t index = test_offset(offset);
    if (index != -1)
    {
        ValidOffset[index] = false;
        offsets[index] = 0;
        m_valid_offsets--;
    }
}

uint8_t SpatialTrackerEntry::get_confidence()
{
    return m_confidence;
}

SpatialTracker::SpatialTracker(String mmuName, core_id_t _core_id)
    :m_core_id(_core_id)
{
    m_num_entries = Sim()->getCfg()->getInt("perf_model/" + mmuName + "/hst/size");
    m_num_offsets = Sim()->getCfg()->getInt("perf_model/" + mmuName + "/hst/offsets");
    m_table.resize(m_num_entries);
    for (uint32_t index = 0; index < m_num_entries; ++index)
    {
        m_table[index] = new SpatialTrackerEntry(m_num_offsets);
    }
}

SpatialTracker::~SpatialTracker()
{
}

void SpatialTracker::update_age(int32_t current)
{
    for (uint32_t index = 0; index < m_table.size(); ++index)
    {
        if ((int32_t)index == current)
        {
            m_table[index]->lru = 0;
        }
        else
        {
            m_table[index]->lru++;
        }
    }
}

int32_t SpatialTracker::find_replacement()
{
    uint32_t max_lru = 0;
    int32_t replacement_index = -1;
    for (uint32_t index = 0; index < m_table.size(); ++index)
    {
        if (!m_table[index]->valid)
        {
            return (int32_t)index;
        }
        else if (m_table[index]->lru >= max_lru)
        {
            max_lru = m_table[index]->lru;
            replacement_index = (int32_t)index;
        }
    }
    return replacement_index;
}

SpatialTrackerEntry *SpatialTracker::lookup(IntPtr VPN)
{
    SpatialTrackerEntry *return_entry = NULL;
    //iterate over the table
    for (uint32_t index = 0; index < m_table.size(); ++index)
    {
        if (m_table[index]->valid && m_table[index]->hugepageVPN == VPN)
        {
            //found entry
            return_entry = m_table[index];
            update_age(index);
            break;
        }
    }
    return return_entry;
}

void SpatialTracker::insert(IntPtr VPN)
{
    int32_t insertion_index = find_replacement();
    if (insertion_index != -1)
    {
        //a valid index
        m_table[insertion_index]->valid = true;
        m_table[insertion_index]->hugepageVPN = VPN;
        m_table[insertion_index]->reset_offsets();
        update_age(insertion_index);
    }
}