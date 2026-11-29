#ifndef ELASTIC_TLB_H
#define ELASTIC_TLB_H

#include "fixed_types.h"
#include "cache.h"
#include "pagetable.h"
#include "lock.h"
#include "hash_map_set.h"
#include "trans_defs.h"
#include "tlb_prefetcher_base.h"
#include "tlb.h"
#include "sim_log.h"

#include <util.h>
#include <unordered_map>
#include <vector>
#include <queue>
#include <memory>


namespace ParametricDramDirectoryMSI
{
    /**
	 * @brief Represents a translation that was evicted from a TLB.
	 * 
	 * Used to track translations that need to be propagated to lower-level TLBs.
	 */
	struct ElasticEvictedTranslation
	{
		IntPtr address;        ///< Virtual address of the translation
		int page_size;         ///< Page size in bits
		IntPtr ppn;            ///< Physical page number
		bool isElastic;    ///< Evicted translation from an elastic TLB?

		ElasticEvictedTranslation() : address(0), page_size(0), ppn(0), isElastic(false) {}
		
		ElasticEvictedTranslation(IntPtr address, int page_size, IntPtr ppn, bool isElastic)
			: address(address), page_size(page_size), ppn(ppn), isElastic(isElastic) {}
	};

	struct utility_tracker
	{
		int lives;
		std::bitset<512> access_map;
	};

	class ElasticTLB
	{
	private:
		UInt32 m_size;
		core_id_t m_core_id;
		String m_name;
		UInt32 m_associativity;
		UInt32 m_num_entries;
		UInt32 m_num_sets;
		UInt32 entry_size;
		bool m_isElastic;

		Cache m_cache;
		String m_type;
		TLBPrefetcherBase **prefetchers;
		int number_of_prefetchers;
		//make m_page_size_list a unique pointer
		
		std::unique_ptr<int[]> m_page_size_list;

		int m_page_sizes;
		bool m_allocate_miss;
		bool m_prefetch;
		int max_prefetch_count;

		
		ComponentLatency m_access_latency;
		
		std::priority_queue<query_entry, std::vector<query_entry>, Compare> entry_priority_queue;
		std::unordered_map<uint64_t, uint32_t> m_pq_region_refcount;  // Region ID → number of PQ entries (for dedup)
		uint32_t m_pq_region_bits;  // Bits to right-shift an address to get region ID (page_shift + region_shift)

		// External observers notified on TLB evictions (e.g., PQ prefetchers
		// registered by the TLB subsystem so that main-TLB evictions reach
		// eviction-aware prefetchers like the recency prefetcher).
		std::vector<TLBPrefetcherBase*> m_victim_observers;

		struct TLBStats
		{
			
			UInt64 m_access, m_hit, m_miss, m_insertions, m_eviction;

			// Instruction vs Data breakdown (meaningful for Unified TLBs)
			UInt64 m_access_instruction, m_access_data;
			UInt64 m_hit_instruction, m_hit_data;
			UInt64 m_miss_instruction, m_miss_data;
			UInt64 m_insertions_instruction, m_insertions_data;
			UInt64 m_eviction_instruction, m_eviction_data;
			UInt64 m_pq_dedup_skipped;  // Prefetches skipped due to PQ region dedup
			UInt64 m_pq_hits;           // Demand hits on prefetch-sourced entries (accuracy numerator)
			UInt64 m_pq_materialized;   // Total prefetch entries materialized into TLB
			UInt64 m_invalidations;

			UInt64 m_utilized;
			UInt64 m_acc_8lt;
			UInt64 m_acc_16;
			UInt64 m_acc_24;
			UInt64 m_acc_32;
			UInt64 m_acc_40;
			UInt64 m_acc_48;
			UInt64 m_acc_56;
			UInt64 m_acc_64;
			UInt64 m_acc_64p;

			UInt64 m_utilized_elastic;
			UInt64 m_acc_1_elastic;
			UInt64 m_acc_2_elastic;
			UInt64 m_acc_3_elastic;
			UInt64 m_acc_4_elastic;
			UInt64 m_acc_5p_elastic;
		} tlb_stats;

		bool m_trackUtility;
		int m_maxLives;
		int m_trackBits;
		//std::map<IntPtr, std::bitset<512>> m_accessTracker;
		std::map<IntPtr, struct utility_tracker> m_accessTracker;
		void record_access(IntPtr address);
		void clear_record(IntPtr address);
		void util_histogram(int usage);
		std::map<IntPtr, std::bitset<512>> m_accessTracker_elastic;
		void record_access_elastic(IntPtr address);
		void clear_record_elastic(IntPtr address);
		void util_histogram_elastic(int usage);

		IntPtr getHugePageVPN(IntPtr address)
		{
			int num_bits_to_mask = 21;
			int mask = (1UL << num_bits_to_mask) - 1;
			return address & ~mask;
		}

		int getHugePageOffset(IntPtr address)
		{
			int page_size = 12;
			int shift = 21 - page_size;
			int mask = (1UL << shift) - 1;
			return (address >> page_size) & mask;
		}

		IntPtr getElasticPageVPN(IntPtr address)
		{
			int num_bits_to_mask = 21;
			int mask = (1UL << num_bits_to_mask) - 1;
			return address & ~mask;
		}

		int getElasticPageOffset(IntPtr address)
		{
			int page_size = m_trackBits;
			int shift = 21 - page_size;
			int mask = (1UL << shift) - 1;
			return (address >> page_size) & mask;
		}

		SimLog *tlb_log;

	public:
		ElasticTLB(String name, String cfgname, core_id_t core_id, ComponentLatency access_latency, UInt32 num_entries, UInt32 associativity, int *page_size_list, int page_sizes, String tlb_type, bool allocate_on_miss, bool elastic, bool track_utility, int track_bits, int track_lives, bool prefetch = false, TLBPrefetcherBase **tpb = NULL, int number_of_prefetchers = 0, int max_prefetch_count = 1000);
		CacheBlockInfo *lookup(IntPtr address, SubsecondTime now, bool model_count, Core::lock_signal_t lock, IntPtr eip, bool modeled, bool count, PageTable *pt, bool instruction = false);
		// Returns: TLBAllocResult with eviction flag, evicted address, evicted page size, evicted PPN
		TLBAllocResult allocate(IntPtr address, SubsecondTime now, bool count, Core::lock_signal_t lock, int page_size, IntPtr ppn, bool self_alloc = false, bool instruction = false);
		TLBtype getType() { return (m_type == "Instruction") ? Instruction : (m_type == "Data") ? Data
																								: Unified; };
		String getName() { return m_name; };
		Cache& getCache() { return m_cache; };
		int getAssoc() { return m_associativity; };
		bool getAllocateOnMiss() { return m_allocate_miss; };
		bool getPrefetch() { return m_prefetch; };
		TLBPrefetcherBase** getPrefetchers() { return prefetchers; };
		int getNumPrefetchers() { return number_of_prefetchers; };
		void addVictimObserver(TLBPrefetcherBase* observer) { m_victim_observers.push_back(observer); }
		int getEntrySize() { return entry_size; };
		SubsecondTime getLatency() { return m_access_latency.getLatency(); };
		bool isElastic() { return m_isElastic; }
		int getElasticShiftSize(int page_size)
		{
		    return page_size - m_page_size_list[0]; //elastic TLBs can suport only one page size
		}
		int getBestFitForElastic(int elastic_page_size)
		{
			for (int i = 0; i < m_page_sizes; i++)
			{
				if (m_page_size_list[i] >= elastic_page_size) //12,21 >= 15
					return m_page_size_list[i] - elastic_page_size;
			}
			return 0;
		}
		bool supportsPageSize(int page_size)
		{
			for (int i = 0; i < m_page_sizes; i++)
			{
				if ((m_isElastic && m_page_size_list[i] <= page_size) //15 <= 21
				    || (m_page_size_list[i] == page_size))
					return true;
			}
			return false;
		}
		int getOptimalPageSize(int page_size) //page_size in-hand
		{
			if (m_isElastic)
			{
				return m_page_size_list[0];
			}
			else
			{
				for (int i = 0; i < m_page_sizes; i++)
				{
					if (m_page_size_list[i] >= page_size) //12,21 >= 15
						return m_page_size_list[i];
				}
			}
			return 0;
		}
		
		/**
		 * @brief Invalidate a TLB entry for a given virtual address
		 * 
		 * Used for TLB shootdown after page migration. Invalidates the entry
		 * matching the given virtual address and page size.
		 * 
		 * @param address Virtual address to invalidate
		 * @param page_size Page size in bits (e.g., 12 for 4KB, 21 for 2MB)
		 * @return True if an entry was found and invalidated
		 */
		bool invalidate(IntPtr address, int page_size);
		
		/**
		 * @brief Check if TLB contains an entry for a given virtual address
		 * 
		 * Used for sanity checks after TLB shootdown. Does NOT update stats or LRU.
		 * 
		 * @param address Virtual address to check
		 * @param page_size Page size in bits (e.g., 12 for 4KB, 21 for 2MB)
		 * @return True if an entry exists for this address
		 */
		bool contains(IntPtr address, int page_size) const;
		
		~ElasticTLB();
	};

}

#endif // TLB_H
