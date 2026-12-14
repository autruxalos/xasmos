/* normalize_xheight.rexx */
parse arg src
if src = '' then do
  say 'usage: regina tools/font/normalize_xheight.rexx FUENTE.h'
  exit 1
end

tmp  = src || '.tmp'
keep = 'd l f i j t'

nlines = 0
do while lines(src) > 0
  nlines = nlines + 1
  line.nlines = linein(src)
end
call stream src, 'c', 'close'

changed = 0
do i = 1 to nlines
  l = line.i
  if pos('[0x', l) = 0 | pos('] = {', l) = 0 then iterate

  parse var l pre '[0x' code '] = {' body '}' post
  ch = d2c(x2d(strip(code)))
  if ch < 'a' | ch > 'z' then iterate
  if wordpos(ch, keep) > 0 then iterate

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

  do r = 0 to 15
    o.r = b.r
  end
  do r = 6 to 12
    s = 8 + trunc(((r - 6) * 4 + 3) / 6)
    b.r = o.s
  end

  out = ''
  do r = 0 to 15
    out = out || '0x' || right(d2x(b.r), 2, '0')
    if r < 15 then out = out || ','
  end
  line.i = pre || '[0x' || code || '] = { ' || out || ' }' || post
  changed = changed + 1
end

address system 'rm -f' tmp
do i = 1 to nlines
  call lineout tmp, line.i
end
call stream tmp, 'c', 'close'
address system 'mv -f' tmp src

say 'minuscules normalized:' changed
exit 0
