import { useQuery } from '@tanstack/react-query';
import tracesAPI from '@/api/endpoints';

/**
 * Hook to fetch list of all services
 */
export function useServices() {
  return useQuery({
    queryKey: ['services'],
    queryFn: tracesAPI.getServices,
    staleTime: 5 * 60 * 1000, // 5 minutes
    retry: 2,
  });
}
