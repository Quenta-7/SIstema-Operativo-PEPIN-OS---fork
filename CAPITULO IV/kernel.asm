[BITS 32]
[ORG 0x1000]

; Muestra un mensaje escribiendo directamente en la RAM de video (VGA)
; La dirección base es 0xB8000. Cada carácter toma 2 bytes: [ASCII][Atributo]
    mov byte [0xB8A00], 'H'
    mov byte [0xB8A01], 0x57  ; CAMBIO DE COLOR: Fondo gris, texto blanco
    mov byte [0xB8A02], 'O'
    mov byte [0xB8A03], 0x0A  ; CAMBIO DE COLOR: Texto verde claro
    mov byte [0xB8A04], 'L'
    mov byte [0xB8A05], 0x4E  ; CAMBIO DE COLOR: Fondo rojo, texto amarillo
    mov byte [0xB8A06], 'A'
    mov byte [0xB8A07], 0x62  ; CAMBIO DE COLOR: Fondo marrón, texto verde
    mov byte [0xB8A08], '!'
    mov byte [0xB8A09], 0x0E  ; CAMBIO DE COLOR: Texto amarillo claro

end:
    jmp end

