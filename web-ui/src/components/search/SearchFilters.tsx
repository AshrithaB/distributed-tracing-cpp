import { useState, useEffect } from 'react';
import { ServiceSelector } from './ServiceSelector';
import { OperationSelector } from './OperationSelector';
import { TimeRangeSelector } from './TimeRangeSelector';
import { SearchFilters as SearchFiltersType, TimeRange } from '@/api/types';
import { toEpochMs, getTimeRangePreset } from '@/utils/time';

interface SearchFiltersProps {
  onSearch: (filters: SearchFiltersType) => void;
}

export function SearchFilters({ onSearch }: SearchFiltersProps) {
  const [service, setService] = useState('');
  const [operation, setOperation] = useState('');
  const [timeRange, setTimeRange] = useState<TimeRange>(getTimeRangePreset('1h'));

  const handleSearch = () => {
    if (!service) {
      return;
    }

    const filters: SearchFiltersType = {
      service,
      start_time: toEpochMs(timeRange.start),
      end_time: toEpochMs(timeRange.end),
      limit: 20,
    };

    if (operation) {
      filters.operation = operation;
    }

    onSearch(filters);
  };

  // Reset operation when service changes
  useEffect(() => {
    setOperation('');
  }, [service]);

  // Auto-search when time range changes (if service is selected)
  useEffect(() => {
    if (service) {
      handleSearch();
    }
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [timeRange]);

  return (
    <div className="card">
      <h2 className="text-lg font-semibold text-gray-900 mb-4">Search Traces</h2>
      <div className="flex flex-wrap gap-4">
        <ServiceSelector value={service} onChange={setService} />
        <OperationSelector service={service || null} value={operation} onChange={setOperation} />
        <TimeRangeSelector onChange={setTimeRange} />
        <div className="flex items-end">
          <button
            onClick={handleSearch}
            disabled={!service}
            className="btn btn-primary disabled:opacity-50 disabled:cursor-not-allowed"
          >
            Search
          </button>
        </div>
      </div>
    </div>
  );
}
