def tokenise_parameters(s: str) -> list:
    l = []
    curr = ''
    double_quote = False
    single_quote = False
    for c in s:
        if c == ' ':
            if double_quote or single_quote:
                curr += c
            else:
                l.append(curr)
                curr = ''
        elif c == '"':
            double_quote ^= True
        elif c == "'":
            single_quote ^= True
        else:
            curr += c
    if curr != '':
        l.append(curr)
    return l