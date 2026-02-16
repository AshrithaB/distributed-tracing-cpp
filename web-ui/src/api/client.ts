import axios, { AxiosError } from 'axios';

// Create axios instance with base configuration
export const apiClient = axios.create({
  baseURL: '/api',
  timeout: 30000, // 30 seconds
  headers: {
    'Content-Type': 'application/json',
  },
});

// Response interceptor for error handling
apiClient.interceptors.response.use(
  (response) => response,
  (error: AxiosError) => {
    // Extract error message
    let errorMessage = 'An unexpected error occurred';

    if (error.response) {
      // Server responded with error status
      errorMessage = `Server error: ${error.response.status}`;
      if (error.response.data && typeof error.response.data === 'object') {
        const data = error.response.data as { error?: string; message?: string };
        errorMessage = data.error || data.message || errorMessage;
      }
    } else if (error.request) {
      // Request made but no response received
      errorMessage = 'No response from server. Please check your connection.';
    } else {
      // Error in request setup
      errorMessage = error.message || errorMessage;
    }

    // Attach user-friendly message to error
    return Promise.reject(new Error(errorMessage));
  }
);

export default apiClient;
