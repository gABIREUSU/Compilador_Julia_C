function fatorial(n::Int)::Int
    if n <= 1
        return 1
    end
    return n * fatorial(n - 1)
end

function somar_ate(limite::Int)::Int
    total::Int = 0
    for i in 1:limite
        total += i
    end
    return total
end

function potencia_de_dois(limite::Int)::Int
    valor::Int = 1
    while valor < limite
        valor *= 2
    end
    return valor
end

soma::Int = somar_ate(5)
media::Float64 = soma / 5.0

if media > 2.5 && soma != 0
    println("media alta: ", media)
elseif media == 2.5
    println("na media")
else
    println("media baixa")
end

println(fatorial(5), " ", potencia_de_dois(100))
