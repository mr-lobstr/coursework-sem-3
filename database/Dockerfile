FROM postgres:17

ENV POSTGRES_USER=postgres
ENV POSTGRES_PASSWORD=root
ENV POSTGRES_DB=testing_system_db

EXPOSE 5432

COPY ./init /docker-entrypoint-initdb.d/