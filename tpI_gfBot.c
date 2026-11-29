//aca va la cosa del github, voy  a subir este codigo

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

struct memory {
	char *response;
	size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
	size_t realsize = size * nmemb;
	struct memory *mem = clientp;
	
	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	if (!ptr)
		return 0;
	
	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), data, realsize);
	mem->size += realsize;
	mem->response[mem->size] = 0;
	
	return realsize;
}

int main(int argc, char *argv[])
{
	if (argc < 2) {
		printf("Error: falta el archivo del token. Uso: %s <archivo_token>\n", argv[0]);
		return 1;
	}
	
	FILE *archivo = fopen(argv[1], "r");
	if (!archivo) {
		printf("Error: no se pudo abrir el archivo %s\n", argv[1]);
		return 1;
	}
	
	char token[256] = {0};
	if (!fgets(token, sizeof(token), archivo)) {
		printf("Error: el archivo esta vacio.\n");
		fclose(archivo);
		return 1;
	}
	fclose(archivo);
	token[strcspn(token, "\r\n")] = '\0';
	
	if (strlen(token) == 0) {
		printf("Error: el token esta vacio.\n");
		return 1;
	}
	
	long long offset = 0;
	printf("gfBot iniciado. Esperando mensajes...\n");
	
	while (1) {
		char url[512];
		if (offset > 0) {
			snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/getUpdates?offset=%lld", token, offset);
		} else {
			snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/getUpdates", token);
		}
		
		CURLcode res;
		CURL *curl = curl_easy_init();
		struct memory chunk = {0};
		
		if (curl) {
			curl_easy_setopt(curl, CURLOPT_URL, url);
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
			
			res = curl_easy_perform(curl);
			
			if (res != 0) {
				printf("Error Codigo: %d\n", res);
			} else if (chunk.response && strstr(chunk.response, "\"message\"") != NULL) {
				char *p_upd = strstr(chunk.response, "\"update_id\"");
				if (p_upd) {
					long long update_id = 0;
					if (sscanf(p_upd, "\"update_id\":%lld", &update_id) == 1) {
						offset = update_id + 1;
					}
				}
				
				long long chat_id = 0;
				char nombre[128] = "usuario";
				char *p_chat = strstr(chunk.response, "\"chat\"");
				if (p_chat) {
					char *p_cid = strstr(p_chat, "\"id\"");
					if (p_cid) sscanf(p_cid, "\"id\":%lld", &chat_id);
					
					char *p_fname = strstr(p_chat, "\"first_name\"");
					if (p_fname) sscanf(p_fname, "\"first_name\":\"%127[^\"]", nombre);
				}
				
				long long fecha = 0;
				char *p_date = strstr(chunk.response, "\"date\"");
				if (p_date) sscanf(p_date, "\"date\":%lld", &fecha);
				
				char texto[512] = "";
				char *p_text = strstr(chunk.response, "\"text\"");
				if (p_text) sscanf(p_text, "\"text\":\"%511[^\"]", texto);
				
				printf("Recibido de %s: %s\n", nombre, texto);
				
				char respuesta[512] = "";
				
				if (strstr(texto, "hola") != NULL || strstr(texto, "Hola") != NULL
					|| strstr(texto, "HOLA") != NULL) {
					snprintf(respuesta, sizeof(respuesta), "Hola, %s", nombre);
				}
				else if (strstr(texto, "chau") != NULL || strstr(texto, "Chau") != NULL
						   || strstr(texto, "CHAU") != NULL) {
					snprintf(respuesta, sizeof(respuesta), "Chau, %s nos vemos", nombre);
				}
				else if (strstr(texto, "gracias") != NULL || strstr(texto, "Gracias") != NULL 
						 || strstr(texto, "GRACIAS") != NULL) {
					snprintf(respuesta, sizeof(respuesta), "De nada, para eso estoy %s",nombre);
				} 
				else if (strstr(texto, "clima") != NULL || strstr(texto, "Clima") != NULL ||
						   strstr(texto, "tiempo") != NULL || strstr(texto, "Tiempo") != NULL ||
						   strstr(texto, "temperatura") != NULL || strstr(texto, "Temperatura") != NULL) {
					
					char ciudad[128] = "Cordoba";
					char *p_en = strstr(texto, " en ");
					char *p_de = strstr(texto, " de ");
					if (p_en && strlen(p_en + 4) > 0) {
						snprintf(ciudad, sizeof(ciudad), "%s", p_en + 4);
					} 
					else if(p_de && strlen(p_de + 4) > 0) {
						snprintf(ciudad, sizeof(ciudad), "%s", p_de + 4);
					}
					else {
						char *p_cl = strstr(texto, "clima ");
						if (!p_cl) p_cl = strstr(texto, "Clima ");
						if (p_cl && strlen(p_cl + 6) > 0) {
							snprintf(ciudad, sizeof(ciudad), "%s", p_cl + 6);
						}
					}
					
					char ciudad_url[256] = "";
					size_t k = 0;
					for (int i = 0; ciudad[i] != '\0' && k + 4 < sizeof(ciudad_url); i++) {
						if (ciudad[i] == ' ') {
							ciudad_url[k++] = '%';
							ciudad_url[k++] = '2';
							ciudad_url[k++] = '0';
						} else {
							ciudad_url[k++] = ciudad[i];
						}
					}
					ciudad_url[k] = '\0';
					
					char url_geo[512];
					snprintf(url_geo, sizeof(url_geo),
							 "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=es&format=json",
							 ciudad_url);
					
					CURL *curl_g = curl_easy_init();
					
					struct memory chunk_g = {0};
					double lat = 0.0, lon = 0.0;
					char lugar_nombre[128] = "";
					char pais[128] = "";
					int ok_geo = 0;
					
					if (curl_g) {
						curl_easy_setopt(curl_g, CURLOPT_URL, url_geo);
						curl_easy_setopt(curl_g, CURLOPT_WRITEFUNCTION, cb);
						curl_easy_setopt(curl_g, CURLOPT_WRITEDATA, (void *)&chunk_g);
						
						if (curl_easy_perform(curl_g) == CURLE_OK && chunk_g.response) {
							char *p_lat = strstr(chunk_g.response, "\"latitude\"");
							char *p_lon = strstr(chunk_g.response, "\"longitude\"");
							char *p_nom = strstr(chunk_g.response, "\"name\"");
							char *p_pais = strstr(chunk_g.response, "\"country\"");
							
							if (p_lat && p_lon &&
								sscanf(p_lat, "\"latitude\":%lf", &lat) == 1 &&
								sscanf(p_lon, "\"longitude\":%lf", &lon) == 1) {
								ok_geo = 1;
								if (p_nom) sscanf(p_nom, "\"name\":\"%127[^\"]", lugar_nombre);
								if (p_pais) sscanf(p_pais, "\"country\":\"%127[^\"]", pais);
							}
						}
						free(chunk_g.response);
						curl_easy_cleanup(curl_g);
					}
					
					int ok_clima = 0;
					if (ok_geo) {
						char url_clima[512];
						snprintf(url_clima, sizeof(url_clima),
								 "https://api.open-meteo.com/v1/forecast?latitude=%lf&longitude=%lf"
								 "&current=temperature_2m,relative_humidity_2m,wind_speed_10m",
								 lat, lon);
						
						CURL *curl_w = curl_easy_init();
						struct memory chunk_w = {0};
						
						if (curl_w) {
							curl_easy_setopt(curl_w, CURLOPT_URL, url_clima);
							curl_easy_setopt(curl_w, CURLOPT_WRITEFUNCTION, cb);
							curl_easy_setopt(curl_w, CURLOPT_WRITEDATA, (void *)&chunk_w);
							
							if (curl_easy_perform(curl_w) == CURLE_OK && chunk_w.response) {
								char *p_curr = strstr(chunk_w.response, "\"current\"");
								double temp = 0.0, viento = 0.0;
								int humedad = 0;
								
								if (p_curr) {
									char *p_t = strstr(p_curr, "\"temperature_2m\"");
									char *p_h = strstr(p_curr, "\"relative_humidity_2m\"");
									char *p_v = strstr(p_curr, "\"wind_speed_10m\"");
									
									if (p_t) sscanf(p_t, "\"temperature_2m\":%lf", &temp);
									if (p_h) sscanf(p_h, "\"relative_humidity_2m\":%d", &humedad);
									if (p_v) sscanf(p_v, "\"wind_speed_10m\":%lf", &viento);
									
									if (strlen(lugar_nombre) > 0 && strlen(pais) > 0) {
										snprintf(respuesta, sizeof(respuesta),
												 "%s, %s: %.1f C, humedad %d%%, viento %.1f km/h",
												 lugar_nombre, pais, temp, humedad, viento);
									} else {
										snprintf(respuesta, sizeof(respuesta),
												 "%s: %.1f C, humedad %d%%, viento %.1f km/h",
												 ciudad, temp, humedad, viento);
									}
									ok_clima = 1;
								}
							}
							free(chunk_w.response);
							curl_easy_cleanup(curl_w);
						}
					}
					
					if (!ok_clima) {
						snprintf(respuesta, sizeof(respuesta), "No pude encontrar el clima para \"%s\".", ciudad);
					}
				} else {
					snprintf(respuesta, sizeof(respuesta), "No estoy programado para responder eso.");
				}
				
				FILE *log_file = fopen("historial.txt", "a");
				if (log_file) {
					fprintf(log_file, "%lld | %s | %s\n", fecha, nombre, texto);
					if (strlen(respuesta) > 0) {
						fprintf(log_file, "%lld | Bot | %s\n", fecha, respuesta);
					}
					fclose(log_file);
				}
				
				if (strlen(respuesta) > 0 && chat_id != 0) {
					char texto_codificado[1024] = "";
					size_t j = 0;
					for (int i = 0; respuesta[i] != '\0' && j + 4 < sizeof(texto_codificado); i++) {
						if (respuesta[i] == ' ') {
							texto_codificado[j++] = '%';
							texto_codificado[j++] = '2';
							texto_codificado[j++] = '0';
						} else {
							texto_codificado[j++] = respuesta[i];
						}
					}
					texto_codificado[j] = '\0';
					
					char url_envio[2048];
					snprintf(url_envio, sizeof(url_envio),
							 "https://api.telegram.org/bot%s/sendMessage?chat_id=%lld&text=%s",
							 token, chat_id, texto_codificado);
					
					CURL *curl_send = curl_easy_init();
					struct memory chunk_send = {0};
					if (curl_send) {
						curl_easy_setopt(curl_send, CURLOPT_URL, url_envio);
						curl_easy_setopt(curl_send, CURLOPT_WRITEFUNCTION, cb);
						curl_easy_setopt(curl_send, CURLOPT_WRITEDATA, (void *)&chunk_send);
						curl_easy_perform(curl_send);
						free(chunk_send.response);
						curl_easy_cleanup(curl_send);
					}
					printf("Respondido: %s\n", respuesta);
				}
			}
			
			free(chunk.response);
			curl_easy_cleanup(curl);
		}
		
		sleep(2);
	}
	
	return 0;
}
