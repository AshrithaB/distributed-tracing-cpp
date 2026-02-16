# Cassandra Initialization Scripts

This directory contains CQL scripts that are automatically executed when the Cassandra container starts.

## Files

- `01-schema.cql` - Main database schema (keyspace, tables, indexes)

## Usage

CQL files in this directory are executed in alphabetical order during Cassandra container initialization. This ensures the schema is ready before services start.
