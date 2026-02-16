import { useQuery } from '@tanstack/react-query';
import tracesAPI from '@/api/endpoints';
import { SearchFilters } from '@/api/types';

/**
 * Hook to fetch a specific trace by ID
 */
export function useTrace(traceId: string | undefined) {
  return useQuery({
    queryKey: ['trace', traceId],
    queryFn: () => tracesAPI.getTrace(traceId!),
    enabled: !!traceId,
    staleTime: 5 * 60 * 1000, // 5 minutes
    retry: 2,
  });
}

/**
 * Hook to search traces with filters
 */
export function useSearchTraces(filters: SearchFilters | null) {
  return useQuery({
    queryKey: ['traces', 'search', filters],
    queryFn: () => tracesAPI.searchTraces(filters!),
    enabled: !!filters && !!filters.service,
    staleTime: 30 * 1000, // 30 seconds
    retry: 2,
  });
}
