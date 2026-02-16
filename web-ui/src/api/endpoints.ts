import apiClient from './client';
import {
  TraceResponse,
  SearchTracesResponse,
  ServicesResponse,
  OperationsResponse,
  SearchFilters,
} from './types';

export const tracesAPI = {
  /**
   * Get a specific trace by ID
   */
  getTrace: async (traceId: string): Promise<TraceResponse> => {
    const response = await apiClient.get<TraceResponse>(`/traces/${traceId}`);
    return response.data;
  },

  /**
   * Search for traces with filters
   */
  searchTraces: async (filters: SearchFilters): Promise<SearchTracesResponse> => {
    const params: Record<string, string | number> = {
      service: filters.service,
    };

    if (filters.operation) {
      params.operation = filters.operation;
    }

    if (filters.start_time) {
      params.start = filters.start_time;
    }

    if (filters.end_time) {
      params.end = filters.end_time;
    }

    if (filters.limit) {
      params.limit = filters.limit;
    }

    if (filters.page_token) {
      params.page_token = filters.page_token;
    }

    const response = await apiClient.get<SearchTracesResponse>('/traces', {
      params,
    });
    return response.data;
  },

  /**
   * Get list of all services
   */
  getServices: async (): Promise<ServicesResponse> => {
    const response = await apiClient.get<ServicesResponse>('/services');
    return response.data;
  },

  /**
   * Get list of operations for a specific service
   */
  getOperations: async (service: string): Promise<OperationsResponse> => {
    const response = await apiClient.get<OperationsResponse>('/operations', {
      params: { service },
    });
    return response.data;
  },

  /**
   * Health check endpoint
   */
  healthCheck: async (): Promise<{ status: string }> => {
    const response = await apiClient.get<{ status: string }>('/health');
    return response.data;
  },
};

export default tracesAPI;
