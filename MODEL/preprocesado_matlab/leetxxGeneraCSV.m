% Script para convertir TXT a CSV - SOLO UN ARCHIVO
clear; clc; close all;

fprintf('=== CONVERSOR TXT A CSV ===\n');
fprintf('SOLO UN ARCHIVO CSV\n\n');

%% Pedir criterio
criterio = input('Criterio para todas las senales (0 o 1): ');
if ~ismember(criterio, [0,1])
    error('Solo 0 o 1 permitido');
end

%% Seleccionar archivos TXT
[archivos, ruta_txt] = uigetfile('*.txt', 'Seleccione los archivos TXT', 'MultiSelect', 'on');
if isequal(archivos, 0)
    fprintf('Cancelado por usuario.\n');
    return;
end
if ischar(archivos)
    archivos = {archivos};
end

fprintf('Procesando %d archivos...\n', length(archivos));

%% NOMBRE ABSOLUTO DEL CSV - SOLO UNO
nombre_csv = 'dataset_wavelet.csv';
ruta_completa = fullfile(pwd, nombre_csv); % SIEMPRE en carpeta actual de MATLAB

fprintf('CSV SIEMPRE en: %s\n', ruta_completa);

%% Verificar si el CSV ya existe
if exist(ruta_completa, 'file')
    fprintf('Leyendo CSV existente...\n');
    datos_existentes = csvread(ruta_completa);
    fprintf('Senales existentes: %d\n', size(datos_existentes, 1));
else
    fprintf('Creando nuevo CSV...\n');
    datos_existentes = [];
end

%% Procesar nuevos archivos
nuevos_datos = [];
for i = 1:length(archivos)
    try
        % Cargar datos del archivo TXT
        archivo_actual = fullfile(ruta_txt, archivos{i});
        datos = load(archivo_actual);
        datos = datos(:)';  % Convertir a fila
        
        % Crear fila: [criterio, datos...]
        fila = [criterio, datos];
        nuevos_datos = [nuevos_datos; fila];
        
        fprintf('Procesado: %s\n', archivos{i});
        
    catch
        fprintf('Error en: %s\n', archivos{i});
    end
end

%% Combinar datos existentes con nuevos
if isempty(datos_existentes)
    datos_finales = nuevos_datos;
else
    % Asegurar mismo numero de columnas
    cols_existentes = size(datos_existentes, 2);
    cols_nuevos = size(nuevos_datos, 2);
    
    if cols_existentes > cols_nuevos
        % Agregar columnas a nuevos datos
        columnas_faltantes = cols_existentes - cols_nuevos;
        padding = zeros(size(nuevos_datos, 1), columnas_faltantes);
        nuevos_datos = [nuevos_datos, padding];
    elseif cols_nuevos > cols_existentes
        % Agregar columnas a datos existentes
        columnas_faltantes = cols_nuevos - cols_existentes;
        padding = zeros(size(datos_existentes, 1), columnas_faltantes);
        datos_existentes = [datos_existentes, padding];
    end
    
    datos_finales = [datos_existentes; nuevos_datos];
end

%% Guardar CSV - SOLO UN ARCHIVO
fprintf('\nGuardando CSV...\n');
csvwrite(ruta_completa, datos_finales);
fprintf('CSV ACTUALIZADO: %s\n', ruta_completa);

%% Mostrar resumen
fprintf('\n=== RESUMEN ===\n');
fprintf('Archivo: %s\n', nombre_csv);
fprintf('Ubicacion: %s\n', pwd);
fprintf('Total senales: %d\n', size(datos_finales, 1));
if ~isempty(datos_existentes)
    fprintf(' - Existentes: %d\n', size(datos_existentes, 1));
end
fprintf(' - Nuevas: %d\n', size(nuevos_datos, 1));
fprintf('Criterio: %d\n', criterio);

fprintf('\nSOLO EXISTE UN ARCHIVO CSV: %s\n', ruta_completa);