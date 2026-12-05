#include "fixed_types.h"
#include <vector>

//hugepage spatial tracker
class SpatialTrackerEntry
{
    private:
        uint8_t m_num_offsets;
        uint8_t m_valid_offsets;
        uint8_t m_confidence;
    public:
        bool valid;
        IntPtr hugepageVPN;
        std::vector<uint8_t> offsets;
        std::vector<bool> ValidOffset;
        uint32_t lru;

        SpatialTrackerEntry() {}
        SpatialTrackerEntry(uint8_t num_supported_offsets);
        ~SpatialTrackerEntry() {}
        void reset_offsets();

        uint8_t valid_offset_count();
        bool is_offsets_full();
        bool is_offsets_empty();
        int8_t test_offset(uint8_t offset);
        int8_t get_any_offset();
        void add_offset(uint8_t offset);
        void remove_offset(uint8_t offset);
        uint8_t get_confidence();
};

class SpatialTracker
{
    private:
        core_id_t m_core_id;
        uint32_t m_num_entries;
        uint8_t m_num_offsets;
        std::vector<SpatialTrackerEntry*> m_table;

        void update_age(int32_t current);
        int32_t find_replacement();
    public:
        SpatialTracker() {}
        SpatialTracker(String mmuName, core_id_t _core_id);
        ~SpatialTracker();

        //access API
        SpatialTrackerEntry *lookup(IntPtr VPN);
        void insert(IntPtr VPN);
};