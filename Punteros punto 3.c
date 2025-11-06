#include <stdio.h>

struct Libro {
	char titulo[50];
	int paginas;
	float precio;
};

int main() {
	struct Libro mi_libro = {"C Avanzado", 500, 45.99};
	struct Libro *ptr_libro = &mi_libro;
	
	printf("Título: %s\n", ptr_libro->titulo);
	printf("Páginas: %d\n", ptr_libro->paginas);
	printf("Precio: %.2f\n", ptr_libro->precio);
	
	ptr_libro->precio *= 1.10; // Aumentar precio en 10%
	printf("Nuevo precio: %.2f\n", ptr_libro->precio);
	
	return 0;
}
