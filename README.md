# BusFinder KRK

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat&logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.20+-064F8C?style=flat&logo=cmake&logoColor=white)
![PostgreSQL](https://img.shields.io/badge/PostgreSQL-15+-4169E1?style=flat&logo=postgresql&logoColor=white)

This is a public transport route-planning engine for the city of Krakow, Poland. It uses a custom implementation of Dijkstra's algorithm to efficiently calculate the fastest routes between locations in the city, utilizing GTFS files for reference.

## Architecture overview
- **Frontend**: React with both a local development Vite setup and a production Nginx web server.
- **Backend**: High performance C++ (based on a custom time-conscious Dijkstra's algorithm implementation) routing engine, using `libpqxx` for database queries, `nanoflann` KD-tree for finding close stops, and an embedded API built using `Crow`.
- **Database**: A `Postgres` database consisting of GTFS data.
- **Scripts**: Python & Bash scripts for automated GTFS fetching, walking-time matrix generation, and schedule loading.
## Dependencies
- Docker
## Installation 
The intended way to run the project is using Docker Compose. It features a default production configuration (`compose.yaml`, nginx server) with an optional local development override (`compose.override.yaml`, Vite server).

Make sure to copy and fill out the `.env` file first:
```bash
cp .env.example .env
```

To launch the development configuration:
```bash
docker compose up --build 
```
For the production nginx server:
```bash
docker compose -f compose.yaml up -d --build
```
This should run the stack on:
- Local development (Vite)
  ```
  http://localhost:5173
  ```
- Production (nginx)
  ```
  http://localhost
  ```

Keep in mind that if you want to run the backend outside a Docker container, you will have to change the entry `host=db` to `host=localhost` in your `.env` file.
