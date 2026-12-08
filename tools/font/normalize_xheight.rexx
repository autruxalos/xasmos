/* normalize_xheight.rexx -- lleva el cuerpo de las minusculas a una altura
 * de x de 7 filas (filas 6..12) en xfont8x16.h.
 * Filas origen 8..12 (5 px) reescaladas por vecino mas cercano.
 * Excepciones: d l f i j t (ascendentes/descendentes, forma propia).
 * Uso: regina tools/font/normalize_xheight.rexx FUENTE.h */
parse arg src
if src = '' then do
  say 'usage: regina tools/font/normalize_xheight.rexx FUENTE.h'
  exit 1
end

tmp  = src || '.tmp'
keep = 'd l f i j t'

/* 1. Leer el archivo completo */
nlines = 0
do while lines(src) > 0
  nlines = nlines + 1
  line.nlines = linein(src)
end
call stream src, 'c', 'close'

/* 2. Reescribir cada minuscula normal */
changed = 0
do i = 1 to nlines
  l = line.i
  if pos('[0x', l) = 0 | pos('] = {', l) = 0 then iterate

  parse var l pre '[0x' code '] = {' body '}' post
  ch = d2c(x2d(strip(code)))
  if ch < 'a' | ch > 'z' then iterate
  if wordpos(ch, keep) > 0 then iterate

  /* 2a. Los 16 bytes pasan a b.0 .. b.15 */
  n = 0
  body = translate(body, ' ', ',')
  do k = 1 to words(body)
    w = word(body, k)
    if left(w, 2) = '0x' then w = substr(w, 3)
    b.n = x2d(w)
    n = n + 1
  end
  if n <> 16 then do
    say 'glifo' code 'tiene' n 'filas, se esperan 16'
    exit 1
  end

  /* 2b. Copia original y reescalado de las filas 6..12 */
  do r = 0 to 15
    o.r = b.r
  end
  do r = 6 to 12
    s = 8 + trunc(((r - 6) * 4 + 3) / 6)
    b.r = o.s
  end

  /* 2c. Reconstruir la linea conservando el comentario */
  out = ''
  do r = 0 to 15
    out = out || '0x' || right(d2x(b.r), 2, '0')
    if r < 15 then out = out || ','
  end
  line.i = pre || '[0x' || code || '] = { ' || out || ' }' || post
  changed = changed + 1
end

/* 3. Escribir en temporal y reemplazar solo si todo ha ido bien */
address system 'rm -f' tmp
do i = 1 to nlines
  call lineout tmp, line.i
end
call stream tmp, 'c', 'close'
address system 'mv -f' tmp src

say 'minusculas normalizadas:' changed
exit 0
