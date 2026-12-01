#include "fixed_types.h"
#include <vector>

//hugepage spatial tracker
class SpatialTrackerEntry
{
    private:
        bool valid;
        IntPtr hugepageVPN;
        std::vector<uint8_t> offsets;
        std::vector<bool> ValidOffset;
        uint32_t lru;
    public:
        SpatialTrackerEntry() {}
        SpatialTrackerEntry(uint8_t num_supported_offsets);
        ~SpatialTrackerEntry() {}
};

class SpatialTracker
{
    private:
        core_id_t m_core_id;
        uint32_t m_num_entries;
        uint8_t m_num_offsets;
        std::vector<SpatialTrackerEntry*> m_table;
    public:
        SpatialTracker() {}
        SpatialTracker(String mmuName, core_id_t _core_id);
        ~SpatialTracker();
};