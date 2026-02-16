import { useState } from 'react';
import { SearchFilters } from '@/components/search/SearchFilters';
import { TraceResultsList } from '@/components/search/TraceResultsList';
import { Pagination } from '@/components/shared/Pagination';
import { Loading } from '@/components/shared/Loading';
import { ErrorMessage } from '@/components/shared/ErrorMessage';
import { useSearchTraces } from '@/hooks/useTraces';
import { SearchFilters as SearchFiltersType } from '@/api/types';

export function TracesSearchPage() {
  const [filters, setFilters] = useState<SearchFiltersType | null>(null);
  const [pageTokens, setPageTokens] = useState<string[]>([]);
  const [currentPage, setCurrentPage] = useState(1);

  const { data, isLoading, error, refetch } = useSearchTraces(filters);

  const handleSearch = (newFilters: SearchFiltersType) => {
    setFilters(newFilters);
    setPageTokens([]);
    setCurrentPage(1);
  };

  const handleNextPage = () => {
    if (data?.next_page_token) {
      setPageTokens([...pageTokens, data.next_page_token]);
      setFilters({
        ...filters!,
        page_token: data.next_page_token,
      });
      setCurrentPage(currentPage + 1);
    }
  };

  const handlePreviousPage = () => {
    if (pageTokens.length > 0) {
      const newTokens = [...pageTokens];
      newTokens.pop();
      const previousToken = newTokens[newTokens.length - 1];

      setPageTokens(newTokens);
      setFilters({
        ...filters!,
        page_token: previousToken,
      });
      setCurrentPage(currentPage - 1);
    } else {
      // Go back to first page
      const { page_token, ...filtersWithoutToken } = filters!;
      setFilters(filtersWithoutToken);
      setCurrentPage(1);
    }
  };

  return (
    <div className="space-y-6">
      <SearchFilters onSearch={handleSearch} />

      {isLoading && <Loading text="Searching traces..." />}

      {error && <ErrorMessage error={error as Error} onRetry={() => refetch()} />}

      {data && !isLoading && (
        <>
          <TraceResultsList traces={data.traces} />
          {data.traces.length > 0 && (
            <Pagination
              hasNextPage={!!data.next_page_token}
              hasPreviousPage={currentPage > 1}
              onNextPage={handleNextPage}
              onPreviousPage={handlePreviousPage}
              currentPage={currentPage}
            />
          )}
        </>
      )}
    </div>
  );
}
