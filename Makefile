.PHONY: all clean pgm multi admin servidor cliente estadisticas buscador cache motor

all: pgm multi admin servidor cliente estadisticas buscador cache motor

pgm: src/main.cpp src/config.cpp src/funcionesUsuarios.cpp src/funcionesPerfiles.cpp src/menu.cpp src/indiceInvertido.cpp calculo/palindromo.cpp calculo/fx.cpp
	g++ -std=c++17 -pthread src/main.cpp src/config.cpp src/funcionesUsuarios.cpp src/funcionesPerfiles.cpp src/menu.cpp src/indiceInvertido.cpp calculo/palindromo.cpp calculo/fx.cpp -o pgm

estadisticas: src/generadorEstadisticas.cpp src/indiceInvertido.cpp
	g++ -std=c++17 -pthread src/generadorEstadisticas.cpp src/indiceInvertido.cpp -o estadisticas

multi: calculo/mainMatrices.cpp calculo/matrices.cpp
	g++ -std=c++17 calculo/mainMatrices.cpp calculo/matrices.cpp -o multi

admin: administrador/mainAdmin.cpp src/config.cpp src/funcionesUsuarios.cpp src/funcionesPerfiles.cpp
	g++ -std=c++17 administrador/mainAdmin.cpp src/config.cpp src/funcionesUsuarios.cpp src/funcionesPerfiles.cpp -o admin

servidor: juego/mainServidor.cpp juego/servidor.cpp juego/comun.cpp src/config.cpp
	g++ -std=c++17 -Wall -pthread juego/mainServidor.cpp juego/servidor.cpp juego/comun.cpp src/config.cpp -o servidor

cliente: juego/mainCliente.cpp juego/comun.cpp src/config.cpp
	g++ -std=c++17 -Wall juego/mainCliente.cpp juego/comun.cpp src/config.cpp -o cliente

buscador: buscador_src/buscador.cpp src/config.cpp include/buscadorComun.h
	g++ -std=c++17 -Wall buscador_src/buscador.cpp src/config.cpp -o buscador

cache: buscador_src/cache.cpp src/config.cpp include/buscadorComun.h
	g++ -std=c++17 -Wall buscador_src/cache.cpp src/config.cpp -o cache

motor: buscador_src/motor.cpp src/config.cpp include/buscadorComun.h
	g++ -std=c++17 -Wall buscador_src/motor.cpp src/config.cpp -o motor

clean:
	rm -f pgm multi admin servidor cliente estadisticas buscador cache motor *.exe
