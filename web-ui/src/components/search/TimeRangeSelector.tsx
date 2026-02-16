import { useState } from 'react';
import { TimeRangePreset, TimeRange } from '@/api/types';
import { getTimeRangePreset } from '@/utils/time';

interface TimeRangeSelectorProps {
  onChange: (range: TimeRange) => void;
}

export function TimeRangeSelector({ onChange }: TimeRangeSelectorProps) {
  const [preset, setPreset] = useState<TimeRangePreset>('1h');

  const handlePresetChange = (newPreset: TimeRangePreset) => {
    setPreset(newPreset);
    if (newPreset !== 'custom') {
      const range = getTimeRangePreset(newPreset);
      onChange(range);
    }
  };

  return (
    <div className="w-64">
      <label htmlFor="timeRange" className="block text-sm font-medium text-gray-700 mb-1">
        Time Range
      </label>
      <select
        id="timeRange"
        value={preset}
        onChange={(e) => handlePresetChange(e.target.value as TimeRangePreset)}
        className="select"
      >
        <option value="1h">Last 1 hour</option>
        <option value="6h">Last 6 hours</option>
        <option value="24h">Last 24 hours</option>
        <option value="7d">Last 7 days</option>
        <option value="custom" disabled>
          Custom (coming soon)
        </option>
      </select>
    </div>
  );
}
