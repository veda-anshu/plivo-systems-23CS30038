def generate():
    poly = 0x11D # x^8 + x^4 + x^3 + x^2 + 1 (AES polynomial)
    # wait, any irreducible polynomial works. Let's use 0x11D
    exp = [0] * 512
    log = [0] * 256
    x = 1
    for i in range(255):
        exp[i] = x
        exp[i + 255] = x
        log[x] = i
        x <<= 1
        if x & 0x100:
            x ^= poly

    print("static const unsigned char gf_exp[512] = {")
    for i in range(0, 512, 16):
        print("    " + ", ".join(f"0x{b:02x}" for b in exp[i:i+16]) + ",")
    print("};")
    
    print("static const unsigned char gf_log[256] = {")
    for i in range(0, 256, 16):
        print("    " + ", ".join(f"0x{b:02x}" for b in log[i:i+16]) + ",")
    print("};")

generate()
