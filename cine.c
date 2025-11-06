/*
* cine.c
* Implementación de las funciones principales del sistema de gestión de cine.
* Contiene las operaciones relacionadas con clientes, asientos, funciones, ventas y reportes.
* Autores: Darcy Alegría y Daniela Gomez
* Fecha: Noviembre de 2025
*/
#include <stdio.h>

#include <stdlib.h>

#include <string.h>

#include <time.h>

#include "cine.h"

/* --- Códigos de color ANSI (para salida con colores en terminal) --- */
#define ANSI_RESET "\x1b[0m"
#define ANSI_MAGENTA "\x1b[35m"
#define ANSI_RED "\x1b[31m"
#define ANSI_GREEN "\x1b[32m"
#define ANSI_YELLOW "\x1b[33m"
#define ANSI_BLUE "\x1b[34m"
#define ANSI_BOLD "\x1b[1m"
#define ANSI_MAG "\x1b[35m"
#define ANSI_CYAN "\x1b[36m"
#define ANSI_BRIGHT_RED "\x1b[91m"
#define ANSI_BRIGHT_BLUE "\x1b[94m"
#define ANSI_BRIGHT_GREEN "\x1b[92m"
#define ANSI_BRIGHT_YELLOW "\x1b[93m"
#define ANSI_BRIGHT_CYAN "\x1b[96m"

/* =========================================
SECCIÓN: GESTIÓN DE CLIENTES
============================================ */
/* Crea dinámicamente una lista de clientes e inicializa sus campos */
ListaClientes * crearListaClientes() {
	ListaClientes * l = (ListaClientes * ) malloc(sizeof(ListaClientes));
	if (!l) return NULL;
	l -> capacidad = 4;
	l -> cantidad = 0;
	l -> clientes = (Cliente * ) malloc(sizeof(Cliente) * l -> capacidad);
	if (!l -> clientes) {
		free(l);
		return NULL;
	}
	return l;
}
/* Libera la memoria usada por la lista de clientes */
void liberarListaClientes(ListaClientes * lista) {
	if (!lista) return;
	free(lista -> clientes);
	free(lista);
}
/* Agrega un cliente a la lista dinámica, redimensionando si es necesario */
void agregarCliente(ListaClientes * lista, Cliente c) {
	if (!lista) return;
	if (lista -> cantidad >= lista -> capacidad) {
		int nueva = lista -> capacidad * 2;
		Cliente * tmp = (Cliente * ) realloc(lista -> clientes, sizeof(Cliente) * nueva);
		if (!tmp) {
			fprintf(stderr, "Error: memoria insuficiente al ampliar lista de clientes.\n");
			return;
		}
		lista -> clientes = tmp;
		lista -> capacidad = nueva;
	}
	lista -> clientes[lista -> cantidad++] = c;
}
/* Guarda los datos de los clientes en un archivo de texto */
void guardarClientesArchivo(const char * ruta, ListaClientes * lista) {
	if (!ruta || !lista) return;
	FILE * f = fopen(ruta, "w");
	if (!f) {
		perror("Error al abrir archivo de clientes");
		return;
	}
	
	// Encabezado
	fprintf(f, "%-20s | %-15s\n", "Nombre", "Telefono");
	fprintf(f, "---------------------------------------------\n");
	
	// Datos de los clientes en formato de columnas
	for (int i = 0; i < lista -> cantidad; ++i) {
		fprintf(f, "%-20s | %-15s\n",
				lista -> clientes[i].nombre,
				lista -> clientes[i].telefono);
	}
	
	fclose(f);
}
/* Carga clientes desde un archivo de texto a la lista en memoria */
void cargarClientesArchivo(const char * ruta, ListaClientes * lista) {
	if (!ruta || !lista) return;
	FILE * f = fopen(ruta, "r");
	if (!f) return;
	char linea[256];
	while (fgets(linea, sizeof(linea), f)) {
		char * p = strchr(linea, '\n');
		if (p) * p = '\0';
		char * sep = strchr(linea, ';');
		if (!sep) continue;
		* sep = '\0';
		Cliente c;
		strncpy(c.nombre, linea, sizeof(c.nombre) - 1);
		c.nombre[sizeof(c.nombre) - 1] = 0;
		strncpy(c.telefono, sep + 1, sizeof(c.telefono) - 1);
		c.telefono[sizeof(c.telefono) - 1] = 0;
		agregarCliente(lista, c);
	}
	fclose(f);
}
/* ===========================================
SECCIÓN: SALA DE CINE (ASIENTOS)
==============================================*/

/* Crea una matriz bidimensional de asientos con memoria dinámica */
Asiento ** crearSala(int filas, int columnas) {
	if (filas <= 0 || columnas <= 0) return NULL;
	Asiento ** mat = (Asiento ** ) malloc(sizeof(Asiento * ) * filas);
	if (!mat) return NULL;
	for (int i = 0; i < filas; ++i) {
		mat[i] = (Asiento * ) malloc(sizeof(Asiento) * columnas);
		if (!mat[i]) {
			for (int k = 0; k < i; ++k) free(mat[k]);
			free(mat);
			return NULL;
		}
	}
	/* Inicializa cada asiento como libre y asigna tipo premium a primeras filas */
	for (int i = 0; i < filas; ++i) {
		for (int j = 0; j < columnas; ++j) {
			mat[i][j].fila = i;
			mat[i][j].columna = j;
			mat[i][j].estado = 0; /* libre */
			/* ejemplo: filas más cercanas al frente (0..1) premium */
			mat[i][j].tipo = (i < (filas / 4)) ? 'P' : 'N';
		}
	}
	return mat;
}
/* Libera la memoria ocupada por la sala de asientos */
void liberarSala(Asiento ** sala, int filas) {
	if (!sala) return;
	for (int i = 0; i < filas; ++i) {
		free(sala[i]);
	}
	free(sala);
}

/* Guarda los datos de una función (sala y metadatos) en un archivo binario */
void guardarFuncionArchivo(const char * ruta, Funcion * funcion) {
	if (!ruta || !funcion) return;
	FILE * f = fopen(ruta, "wb");
	if (!f) {
		perror("guardarFuncionArchivo fopen");
		return;
	}
	/* Guardamos dimensiones, precios y la matriz de estados y tipos y metadatos básicos */
	fwrite( & funcion -> filas, sizeof(int), 1, f);
	fwrite( & funcion -> columnas, sizeof(int), 1, f);
	fwrite( & funcion -> precio_normal, sizeof(float), 1, f);
	fwrite( & funcion -> precio_premium, sizeof(float), 1, f);
	/* escribir titulo y horario */
	fwrite(funcion -> pelicula.titulo, sizeof(char), 100, f);
	fwrite(funcion -> pelicula.genero, sizeof(char), 50, f);
	fwrite(funcion -> horario, sizeof(char), 20, f);
	/* matriz de asientos: por cada asiento: estado (int) y tipo (char) */
	for (int i = 0; i < funcion -> filas; ++i) {
		for (int j = 0; j < funcion -> columnas; ++j) {
			fwrite( & funcion -> sala[i][j].estado, sizeof(int), 1, f);
			fwrite( & funcion -> sala[i][j].tipo, sizeof(char), 1, f);
		}
	}
	fclose(f);
}

/* Carga una función completa desde archivo binario */
int cargarFuncionArchivo(const char * ruta, Funcion * funcion) {
	if (!ruta || !funcion) return 0;
	FILE * f = fopen(ruta, "rb");
	if (!f) return 0;
	int filas, columnas;
	float pn, pp;
	if (fread( & filas, sizeof(int), 1, f) != 1) {
		fclose(f);
		return 0;
	}
	if (fread( & columnas, sizeof(int), 1, f) != 1) {
		fclose(f);
		return 0;
	}
	if (fread( & pn, sizeof(float), 1, f) != 1) {
		fclose(f);
		return 0;
	}
	if (fread( & pp, sizeof(float), 1, f) != 1) {
		fclose(f);
		return 0;
	}
	
	char titulo[100], genero[50], horario[20];
	if (fread(titulo, sizeof(char), 100, f) != 100) {
		fclose(f);
		return 0;
	}
	if (fread(genero, sizeof(char), 50, f) != 50) {
		fclose(f);
		return 0;
	}
	if (fread(horario, sizeof(char), 20, f) != 20) {
		fclose(f);
		return 0;
	}
	
	funcion -> filas = filas;
	funcion -> columnas = columnas;
	funcion -> precio_normal = pn;
	funcion -> precio_premium = pp;
	strncpy(funcion -> pelicula.titulo, titulo, sizeof(funcion -> pelicula.titulo) - 1);
	funcion -> pelicula.titulo[sizeof(funcion -> pelicula.titulo) - 1] = '\0';
	strncpy(funcion -> pelicula.genero, genero, sizeof(funcion -> pelicula.genero) - 1);
	funcion -> pelicula.genero[sizeof(funcion -> pelicula.genero) - 1] = '\0';
	strncpy(funcion -> horario, horario, sizeof(funcion -> horario) - 1);
	funcion -> horario[sizeof(funcion -> horario) - 1] = '\0';
	
	Asiento ** mat = crearSala(filas, columnas);
	if (!mat) {
		fclose(f);
		return 0;
	}
	
	for (int i = 0; i < filas; ++i) {
		for (int j = 0; j < columnas; ++j) {
			int estado;
			char tipo;
			if (fread( & estado, sizeof(int), 1, f) != 1) {
				liberarSala(mat, filas);
				fclose(f);
				return 0;
			}
			if (fread( & tipo, sizeof(char), 1, f) != 1) {
				liberarSala(mat, filas);
				fclose(f);
				return 0;
			}
			mat[i][j].estado = estado;
			mat[i][j].tipo = tipo;
		}
	}
	funcion -> sala = mat;
	fclose(f);
	return 1;
}

/* Muestra visualmente la sala de cine con colores para estados y tipos */
void mostrarSala(Funcion * funcion) {
	if (!funcion || !funcion -> sala) return;
	printf("\nSALA DE CINE - %s\n", funcion -> pelicula.titulo);
	printf("Genero: %s\tHorario: %s\n\n", funcion -> pelicula.genero, funcion -> horario);
	/* numeración de columnas */
	printf("    ");
	for (int c = 0; c < funcion -> columnas; ++c) {
		printf("%2d ", c + 1);
	}
	printf("\n");
	
	/* dibujar "pantalla" */
	int total_width = funcion -> columnas * 3 + 4;
	for (int i = 0; i < total_width; ++i) printf("-");
	printf("\n         [PANTALLA]            \n");
	for (int i = 0; i < total_width; ++i) printf("-");
	printf("\n");
	
	for (int f = 0; f < funcion -> filas; ++f) {
		char fila_letra = 'A' + f;
		printf("%c ", fila_letra);
		for (int c = 0; c < funcion -> columnas; ++c) {
			Asiento * a = & funcion -> sala[f][c];
			const char * symbol = "[O]"; /* libre */
			const char * color = ANSI_GREEN;
			if (a -> estado == 1) {
				symbol = "[X]";
				color = ANSI_RED;
			}
			if (a -> tipo == 'P') {
				/* premium corner - mark with different text color background */
				/* use cyan for premium background */
				if (a -> estado == 0) color = ANSI_CYAN;
				else if (a -> estado == 1) color = ANSI_MAG;
			}
			printf("%s%s%s", color, symbol, ANSI_RESET);
		}
		printf("\n");
	}
	printf("\nLeyenda: %s[O]%s Libre  %s[X]%s Ocupado  %s(azul premium)%s\n",
		   ANSI_GREEN, ANSI_RESET, ANSI_RED, ANSI_RESET, ANSI_CYAN, ANSI_RESET);
}

/* Genera un reporte en texto con el estado de la sala y lista de clientes */
void generarReporte(Funcion * funcion, ListaClientes * listaClientes,
					const char * ruta) {
	if (!funcion || !ruta) return;
	FILE * f = fopen(ruta, "w");
	if (!f) {
		perror("generarReporte fopen");
		return;
	}
	fprintf(f, "REPORTE - %s\nHorario: %s\n\n", funcion -> pelicula.titulo, funcion -> horario);
	fprintf(f, "Asientos (L=libre, O=ocupado, R=reservado)\n");
	for (int i = 0; i < funcion -> filas; ++i) {
		for (int j = 0; j < funcion -> columnas; ++j) {
			char s = (funcion -> sala[i][j].estado == 0) ? 'L' : (funcion -> sala[i][j].estado == 1 ? 'O' : 'R');
			fprintf(f, "%c", s);
		}
		fprintf(f, "\n");
	}
	fprintf(f, "\nClientes registrados:\n");
	for (int i = 0; listaClientes && i < listaClientes -> cantidad; ++i) {
		fprintf(f, "%d. %s - %s\n", i + 1, listaClientes -> clientes[i].nombre, listaClientes -> clientes[i].telefono);
	}
	fclose(f);
}
					/* =====================================
					SECCIÓN: VENTA DE ASIENTOS
					======================================== */
					/* Verifica si un código ingresado corresponde a una promoción válida */
					static int es_codigo_promocional(const char * code) {
						if (!code) return 0;
						if (strcasecmp(code, "BURGERKING") == 0) return 1;
						if (strcasecmp(code, "ZARA2025") == 0) return 1;
						return 0;
					}
					
					/* Solicita el día de la semana al usuario y devuelve un número 0..6 (domingo..sábado) */
					static int pedirDiaSemana() {
						char dia[32];
						printf("Ingrese dia de la semana (lunes,martes,..domingo): ");
						if (!fgets(dia, sizeof(dia), stdin)) return -1;
						char * p = strchr(dia, '\n');
						if (p) * p = 0;
						for (char * q = dia;* q; ++q)
							if ( * q >= 'A' && * q <= 'Z') * q = * q - 'A' + 'a';
						if (strcmp(dia, "domingo") == 0) return 0;
						if (strcmp(dia, "lunes") == 0) return 1;
						if (strcmp(dia, "martes") == 0) return 2;
						if (strcmp(dia, "miercoles") == 0 || strcmp(dia, "miercoles") == 0) return 3;
						if (strcmp(dia, "jueves") == 0) return 4;
						if (strcmp(dia, "viernes") == 0) return 5;
						if (strcmp(dia, "sabado") == 0 || strcmp(dia, "sabado") == 0) return 6;
						return -1;
					}
					/* Permite vender múltiples asientos aplicando reglas de descuento y promociones */
					int venderAsientos(Funcion * funcion, ListaClientes * listaClientes) {
						if (!funcion || !funcion -> sala || !listaClientes) return 0;
						mostrarSala(funcion);
						/* Muestra las promociones disponibles */
						printf("%s======================================%s\n", ANSI_MAGENTA, ANSI_RESET);
						printf("%s        PROMOCIONES Y DESCUENTOS     %s\n", ANSI_CYAN, ANSI_RESET);
						printf("%s======================================%s\n", ANSI_MAGENTA, ANSI_RESET);
						
						printf("%s- Martes:%s 2x1 en todas las entradas.\n", ANSI_YELLOW, ANSI_RESET);
						printf("%s- Miercoles:%s 15%% de descuento si vienen en pareja o mas.\n", ANSI_YELLOW, ANSI_RESET);
						printf("%s- Viernes:%s 20%% familiar (3 o mas).\n", ANSI_YELLOW, ANSI_RESET);
						printf("%s- Fin de semana:%s sin descuentos, pero mucha diversion.\n", ANSI_YELLOW, ANSI_RESET);
						
						printf("\n%s Codigos promocionales:%s\n", ANSI_GREEN, ANSI_RESET);
						printf("   %sBURGERKING%s  30%% de descuento.\n", ANSI_CYAN, ANSI_RESET);
						printf("   %sZARA2025%s    30%% de descuento.\n", ANSI_CYAN, ANSI_RESET);
						
						printf("%s======================================%s\n\n", ANSI_MAGENTA, ANSI_RESET);
						
						/* Solicita cantidad de asientos a comprar */
						printf("Ingrese la cantidad de asientos que desea comprar: ");
						int cantidad = validarEnteroEnRango(1, funcion -> filas * funcion -> columnas);
						if (cantidad <= 0) return 0;
						
						int dia = pedirDiaSemana();
						if (dia < 0) {
							printf("Dia inválido. Se considera sin descuento.\n");
						}
						/* Solicita código promocional */
						char promocode[64];
						printf("Ingrese codigo promocional (ENTER para omitir): ");
						if (!fgets(promocode, sizeof(promocode), stdin)) promocode[0] = 0;
						char * p = strchr(promocode, '\n');
						if (p) * p = 0;
						
						/* Selección de asientos individuales */
						int vendidos = 0;
						int intentos = 0;
						float total = 0.0f;
						int filasVendidos[100];
						int colsVendidos[100];
						while (vendidos < cantidad) {
							printf("Selecciona el asiento %d de %d (formato: letra fila, numero columna. Ej: A 3): ", vendidos + 1, cantidad);
							char linea[128];
							if (!fgets(linea, sizeof(linea), stdin)) break;
							int filaI = -1, colI = -1;
							char letra;
							if (sscanf(linea, " %c %d", & letra, & colI) != 2) {
								printf("Formato inválido. Intente de nuevo.\n");
								intentos++;
								if (intentos > 6) {
									printf("Demasiados intentos. Cancela venta.\n");
									return 0;
								}
								continue;
							}
							if (letra >= 'a' && letra <= 'z') letra = letra - 'a' + 'A';
							filaI = letra - 'A';
							colI = colI - 1;
							if (filaI < 0 || filaI >= funcion -> filas || colI < 0 || colI >= funcion -> columnas) {
								printf("Coordenadas fuera de rango. Filas A..%c columnas 1..%d\n", 'A' + funcion -> filas - 1, funcion -> columnas);
								continue;
							}
							Asiento * a = & funcion -> sala[filaI][colI];
							if (a -> estado == 1) {
								printf("Asiento ya ocupado.\n");
								continue;
							}
							/* marcar ocupado y agregar cliente */
							a -> estado = 1;
							float precio_unit = (a -> tipo == 'P') ? funcion -> precio_premium : funcion -> precio_normal;
							total += precio_unit;
							vendidos++;
							filasVendidos[vendidos - 1] = filaI;
							colsVendidos[vendidos - 1] = colI;
						}
						
						/* Aplica descuentos según día y código promocional */
						float descuento_porcentaje = 0.0f;
						if (es_codigo_promocional(promocode)) {
							descuento_porcentaje = 0.30f;
							printf("Codigo promocional valido: 30%% aplicados.\n");
						} else {
							if (dia == 2) {
								/* Martes: 2x1 real */
								int pares = cantidad / 2; // cada par paga 1
								float ahorro = 0.0f;
								
								// calcular el ahorro exacto según el tipo de asiento seleccionado
								// Si todos son del mismo tipo, mejor aún:
								// Si el primer asiento fue premium, asumimos todos premium 
								// Si no, se toma promedio 
								if (pares > 0) {
									// ahorro = precio de 1 entrada por cada par
									ahorro = pares * (total / cantidad);
									total -= ahorro;
								}
								
								printf("Martes 2x1: pagas %d entradas por %d personas. Ahorro: %.0f pesos.\n",
									   cantidad - pares, cantidad, ahorro);
							} else if (dia == 3 && cantidad > 1) {
								/* miercoles */
								descuento_porcentaje = 0.15f;
							} else if (dia == 5 && cantidad > 2) {
								/* viernes */
								descuento_porcentaje = 0.20f;
							} else {}
						}
						if (descuento_porcentaje > 0.0f) {
							float ahorro = total * descuento_porcentaje;
							total -= ahorro;
							printf("Descuento aplicado: %.0f%% => ahorro %.2f\n", descuento_porcentaje * 100.0f , ahorro);
						}
						/* Confirmación de compra */
						printf("Total a pagar: %.0f pesos. Confirmar pago? (si/no): ", total);
						char conf[8];
						if (!fgets(conf, sizeof(conf), stdin)) return 0;
						/* Si el usuario cancela, se revierten los asientos ocupados */
						if (conf[0] != 's' && conf[0] != 'S') {
							printf("\nVenta cancelada por el usuario. Restaurando asientos...\n");
							for (int i = 0; i < vendidos; i++) {
								int f = filasVendidos[i];
								int c = colsVendidos[i];
								funcion -> sala[f][c].estado = 0; // los vuelve a marcar como libres
							}
							printf("Asientos restaurados exitosamente.\n");
							return 0;
						}
						/* Registro de clientes tras confirmar el pago */
						printf("Venta realizada. Imprimiendo recibo...\n");
						for (int i = 0; i < cantidad; i++) {
							Cliente c;
							printf("\nCliente #%d\n", i + 1);
							printf("Ingrese nombre del cliente: ");
							if (!fgets(c.nombre, sizeof(c.nombre), stdin)) {
								strcpy(c.nombre, "Anonimo");
							}
							char * q = strchr(c.nombre, '\n');
							if (q) * q = 0;
							printf("Ingrese telefono: ");
							if (!fgets(c.telefono, sizeof(c.telefono), stdin)) {
								strcpy(c.telefono, "");
							}
							q = strchr(c.telefono, '\n');
							if (q) * q = 0;
							agregarCliente(listaClientes, c);
						}
						
						return 1;
					}
					
					/* ===========================================
					SECCIÓN: MENÚS Y UTILIDADES
					============================================== */
					/* Muestra la cartelera de funciones disponibles */
					void mostrarCartelera(Funcion ** funciones, int nfunc) {
						printf("%s*******************************************************************%s\n", ANSI_BRIGHT_GREEN, ANSI_RESET);
						printf("%s                CARTELERA DE HOY        %s\n", ANSI_BRIGHT_RED, ANSI_RESET);
						printf("%s*******************************************************************%s\n", ANSI_BRIGHT_GREEN, ANSI_RESET);
						
						for (int i = 0; i < nfunc; ++i) {
							printf("%d) %s%-20s%s | %s%-10s%s | Horario: %s\n",
								   i + 1,
								   ANSI_BRIGHT_CYAN, funciones[i] -> pelicula.titulo, ANSI_RESET,
								   ANSI_BRIGHT_YELLOW, funciones[i] -> pelicula.genero, ANSI_RESET,
								   funciones[i] -> horario);
						}
						
						printf("%s*******************************************************************%s\n\n", ANSI_BRIGHT_GREEN, ANSI_RESET);
					}
					/* Muestra el menú principal del sistema */
					void mostrarMenuPrincipal() {
						printf("%s========================================%s\n", ANSI_CYAN, ANSI_RESET);
						printf("%s||   BIENVENIDO A CINEMA HOLLYWOOD  ||%s\n", ANSI_MAGENTA, ANSI_RESET);
						printf("%s========================================%s\n", ANSI_CYAN, ANSI_RESET);
						printf("1. Mostrar cartelera\n");
						printf("2. Mostrar sala de cine\n");
						printf("3. Vender asiento(s)\n");
						printf("4. Ver lista de clientes \n");
						printf("5. Guardar reporte de pelicula en archivos (ver sala y clientes)\n");
						printf("6. Guardar estado actual del cine \n");
						printf("7. Cargar estado del cine guardado\n");
						printf("8. Salir\n");
					}
					
					/* Valida que la entrada del usuario sea un número entero dentro de un rango */
					int validarEnteroEnRango(int min, int max) {
						int val = 0;
						char linea[128];
						if (!fgets(linea, sizeof(linea), stdin)) return -1;
						if (sscanf(linea, "%d", & val) != 1) return -1;
						if (val < min || val > max) return -1;
						return val;
					}
					/* Limpia el buffer de entrada estándar (stdin) */
					void clear_input_buffer() {
						int c;
						while ((c = getchar()) != '\n' && c != EOF) {}
					}
