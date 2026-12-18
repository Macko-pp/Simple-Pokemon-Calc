FROM gcc:14.2 AS build

# Create the folder /app and work inside it.
WORKDIR /app
COPY pokecalc.c .
COPY csvparser.c .
COPY csvparser.h .
COPY pokedex.csv .

# Compile the code into a program called pokecalc.
RUN gcc -static pokecalc.c csvparser.c -o pokecalc

FROM scratch
ARG VERSION=1.0
LABEL version="${VERSION}"
COPY --from=build /app/pokecalc /pokecalc
COPY --from=build /app/pokedex.csv /pokedex.csv

# Run as a non-root user (65534 = "nobody")
USER 65534:65534

# When the container starts, run /expo. 
# Any arguments you pass to docker run are handed to it.
ENTRYPOINT ["/pokecalc"]
