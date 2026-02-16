import { useQuery } from '@tanstack/react-query';
import tracesAPI from '@/api/endpoints';

/**
 * Hook to fetch operations for a specific service
 */
export function useOperations(service: string | null) {
  return useQuery({
    queryKey: ['operations', service],
    queryFn: () => tracesAPI.getOperations(service!),
    enabled: !!service,
    staleTime: 5 * 60 * 1000, // 5 minutes
    retry: 2,
  });
}
