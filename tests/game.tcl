set throttle off
set output [file normalize [file join [file dirname [info script]] .. out game-test]]
set case $::env(ALCATRAZ_GAME_CASE)
set file [open [file join $output .. alcatraz.noi] r]
set symbols [read $file]
close $file
if {![regexp {DEF _g_Font_MGL_Sample6 (0x[0-9A-Fa-f]+)} $symbols -> address]} {
	error "fonte nao encontrada"
}
set file [open [file join $output .. alcatraz.com] rb]
fconfigure $file -translation binary
seek $file [expr {$address - 0x100}]
set font [read $file 2052]
close $file

proc pixel {image x y} {
	binary scan $image @[expr {$y * 128 + $x / 2}]c pair
	expr {$x % 2 ? ($pair & 15) : (($pair >> 4) & 15)}
}

proc text_matches {image x y text} {
	binary scan $::font @2cu first
	foreach character [split $text ""] {
		scan $character %c code
		if {$code == 32} {
			incr x 6
			continue
		}
		for {set row 0} {$row < 8} {incr row} {
			binary scan $::font @[expr {4 + ($code - $first) * 8 + $row}]c bits
			for {set col 0} {$col < 6} {incr col} {
				if {($bits & (0x80 >> $col)) &&
					[pixel $image [expr {$x + $col}] [expr {$y + $row}]] != 9} {return 0}
			}
		}
		incr x 6
	}
	return 1
}

proc fail {message} {
	set file [open [file join $::output "$::case.log"] w]
	puts $file "FAIL $message"
	close $file
	exit
}

proc save_screen {name image} {
	foreach {suffix data} [list vram $image palette [debug read_block {VDP palette} 0 32]] {
		set file [open [file join $::output "$name.$suffix"] wb]
		fconfigure $file -translation binary
		puts -nonewline $file $data
		close $file
	}
}

proc press {row mask} {
	keymatrixdown $row $mask
	after time 0.16 [list keymatrixup $row $mask]
}

proc send_next {} {
	if {![llength $::keys]} {
		after time 0.5 verify_step
		return
	}
	set key [lindex $::keys 0]
	set ::keys [lrange $::keys 1 end]
	if {$key eq "ENTER"} {
		press 7 0x80
	} elseif {$key eq "BACK"} {
		press 7 0x20
	} elseif {$key eq "LEFT"} {
		press 8 0x10
	} elseif {$key eq "RIGHT"} {
		press 8 0x80
	} elseif {$key eq " "} {
		press 8 0x01
	} else {
		set index [string first $key ABCDEFGHIJKLMNOPQRSTUVWXYZ]
		if {$index < 0} {fail "tecla inesperada $key"}
		if {$index < 2} {
			set row 2
			set bit [expr {$index + 6}]
		} else {
			set row [expr {3 + ($index - 2) / 8}]
			set bit [expr {($index - 2) % 8}]
		}
		press $row [expr {1 << $bit}]
	}
	after time 0.34 send_next
}

proc next_step {} {
	if {$::step >= [llength $::steps]} {
		press 7 0x04
		after time 4 {
			if {([debug read {VDP regs} 0] & 14) == 6} {fail "Esc nao retornou ao DOS"}
			screenshot -raw [file join $::output "$::case-exit.png"]
			set file [open [file join $::output "$::case.log"] w]
			puts $file PASS
			close $file
			exit
		}
		return
	}
	lassign [lindex $::steps $::step] command expected inventory expected_room
	set ::expected $expected
	set ::inventory $inventory
	set ::command $command
	set ::expected_room $expected_room
	incr ::step
	if {$command eq "<LEFT>"} {
		set ::keys {LEFT}
	} elseif {$command eq "<RIGHT>"} {
		set ::keys {RIGHT}
	} elseif {$command eq "<FULL>"} {
		set ::keys [split [string repeat A 31] ""]
	} elseif {$command eq "<ENTER>"} {
		set ::keys {ENTER}
	} elseif {$command eq "<BACKSPACE>"} {
		if {$::case eq "pt"} {
			set ::keys {P E G U X BACK E { } C A M A ENTER}
		} else {
			set ::keys {T A K X BACK E { } B E D ENTER}
		}
	} else {
		set ::keys [split $command ""]
		lappend ::keys ENTER
	}
	send_next
}

proc verify_step {} {
	set image [debug read_block VRAM 0 27136]
	if {![text_matches $image 8 119 $::expected]} {
		save_screen "failed-$::step" $image
		fail "comando $::command: resposta esperada $::expected"
	}
	if {$::expected_room ne "" &&
		![text_matches $image 8 2 "ALCATRAZ / $::expected_room"]} {
		fail "comando $::command: sala esperada $::expected_room"
	}
	if {$::inventory eq "EMPTY"} {
		set label [expr {$::case eq "pt" ? "VAZIO" : "EMPTY"}]
		if {![text_matches $image 166 40 $label]} {fail "inventario deveria estar vazio"}
	} elseif {$::inventory ne "-"} {
		set y 34
		foreach item [split $::inventory "+"] {
			if {![text_matches $image 182 $y $item]} {fail "inventario: esperado $item em $y"}
			incr y 10
		}
	}
	if {$::command eq "OLHE" && $::expected eq "VOCE ESTA EM SUA CELA." &&
		![text_matches $image 68 130 ", CORDA"]} {
		fail "corda deixada na cela nao aparece na descricao"
	}
	if {$::command eq "LOOK" && $::expected eq "YOU ARE IN YOUR CELL." &&
		![text_matches $image 62 130 ", ROPE"]} {
		fail "rope deixada na cela nao aparece na descricao"
	}
	if {$::command eq "OLHE" && $::expected eq "VOCE ESTA NO CORREDOR." &&
		![text_matches $image 8 130 "AQUI: COMIDA"]} {
		fail "comida deixada no corredor nao aparece na descricao"
	}
	if {$::command eq "LOOK" && $::expected eq "YOU ARE IN THE CORRIDOR." &&
		![text_matches $image 8 130 "HERE: FOOD"]} {
		fail "food deixada no corredor nao aparece na descricao"
	}
	if {$::command in {"PEGUE LENCOL" "TAKE SHEET"} && [pixel $image 65 65] == 12} {
		fail "lencol carregado ou consumido ainda aparece na cama"
	}
	if {$::command in {"SOLTE LENCOL" "LEAVE SHEET"} && [pixel $image 65 65] != 12} {
		fail "lencol deixado nao aparece na cena"
	}
	if {$::command in {"PECA COMIDA GUARDA" "ASK FOOD OFFICER"} &&
		[pixel $image 110 42] == 10} {
		fail "guarda continua na cena depois de sair"
	}
	if {$::command in {"ABRA GRADES CHAVE" "OPEN BARS KEYS"} &&
		$::expected in {"AS GRADES ABRIRAM!" "THE BARS ARE OPEN!"} &&
		[pixel $image 16 40] == 8} {
		fail "as grades continuam fechadas na cena"
	}
	if {$::expected_room eq "R066" &&
		$::command in {"O" "W"} &&
		$::expected in {"AS GRADES IMPEDEM A PASSAGEM." "THE BARS BLOCK YOUR WAY."} &&
		[pixel $image 16 40] != 8} {
		fail "grades de R066 deveriam continuar fechadas"
	}
	if {$::command in {"SOLTE COMIDA" "LEAVE FOOD"} && [pixel $image 48 90] != 11} {
		fail "comida deixada nao aparece na cena"
	}
	if {$::case eq "pt" && !$::guard_saved && $::expected eq "VOCE ESTA JUNTO AS GRADES."} {
		if {[pixel $image 110 42] != 10 || [pixel $image 16 40] != 8} {
			fail "guarda ou grades fechadas ausentes na cena"
		}
		set ::guard_saved 1
		save_screen guard $image
	}
	if {$::case eq "pt" && !$::corridor_saved && $::expected eq "VOCE ESTA NO CORREDOR."} {
		set ::corridor_saved 1
		save_screen corridor $image
	}
	if {$::command in {"OLHE" "LOOK"} && $::expected_room eq "R064"} {
		set expected_here [expr {$::case eq "pt" ? "AQUI: PRESIDIARIO" : "HERE: PRISONER"}]
		if {$::inventory in {"CORDA+COMIDA" "ROPE+FOOD"}} {
			append expected_here [expr {$::case eq "pt" ? ", COBERTOR" : ", BLANKET"}]
		}
		if {![text_matches $image 8 130 $expected_here]} {
			fail "inmate or blanket missing from the room description"
		}
	}
	next_step
}

proc start_game {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::case eq "pt" ? "ALCATRAZ  /  CELA" : "ALCATRAZ  /  CELL"}]
	set room [expr {$::case eq "pt" ? "VOCE ESTA EM SUA CELA." : "YOU ARE IN YOUR CELL."}]
	set sheet [expr {$::case eq "pt" ? ", LENCOL" : ", SHEET"}]
	set empty [expr {$::case eq "pt" ? "VAZIO" : "EMPTY"}]
	set sheet_x [expr {$::case eq "pt" ? 68 : 62}]
	if {![info exists ::env(ALCATRAZ_EXIT_TEST)] &&
		(![text_matches $image 8 2 $title] || ![text_matches $image 8 119 $room] ||
		![text_matches $image $sheet_x 130 $sheet] || ![text_matches $image 166 40 $empty] ||
		[pixel $image 6 18] != 2 || [pixel $image 6 100] != 6 ||
		[pixel $image 65 65] != 12)} {
		fail "tela inicial da cela, objetos ou paleta"
	}
	set throttle on
	after time 0.3 {
		screenshot -raw [file join $::output "$::case.png"]
		set throttle off
		if {[info exists ::env(ALCATRAZ_EXIT_TEST)]} {
			press 7 0x04
			after time 4 {
				set file [open [file join $::output "$::case-exit.regs"] w]
				puts $file [debug read {VDP regs} 0]
				close $file
				set file [open [file join $::output "$::case-exit.vram"] wb]
				fconfigure $file -translation binary
				puts -nonewline $file [debug read_block VRAM 6144 960]
				close $file
				screenshot -raw [file join $::output "$::case-exit.png"]
				set file [open [file join $::output "$::case.log"] w]
				puts $file PASS
				close $file
				exit
			}
			return
		}
		set ::step 0
		set ::guard_saved 0
		set ::corridor_saved 0
		set ::expected_room ""
		next_step
	}
}

if {$case eq "pt"} {
	set steps {
		{N {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{S {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{L {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{O {VOCE ESTA JUNTO AS GRADES.} EMPTY}
		{N {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{S {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{O {AS GRADES IMPEDEM A PASSAGEM.} EMPTY}
		{<LEFT> {AS GRADES IMPEDEM A PASSAGEM.} EMPTY}
		{L {VOCE ESTA EM SUA CELA.} EMPTY}
		{<BACKSPACE> {NAO DA PARA PEGAR A CAMA.} EMPTY}
		{{EXAMINE CAMA} {A CAMA E FEITA DE TIJOLOS.} EMPTY}
		{{PEGUE LENCOL} {PEGOU.} LENCOL}
		{{PEGUE LENCOL} {VOCE JA ESTA CARREGANDO.} LENCOL}
		{{SOLTE LENCOL} {DEIXOU AQUI.} EMPTY}
		{{RASGUE LENCOL} {O LENCOL VIROU TIRAS.} TIRAS}
		{{AMARRE TIRAS} {AS TIRAS VIRARAM UMA CORDA.} CORDA}
		{{SOLTE CORDA} {DEIXOU AQUI.} EMPTY}
		{OLHE {VOCE ESTA EM SUA CELA.} EMPTY}
		{{PEGUE CORDA} {PEGOU.} CORDA}
		{{SOLTE TIRAS} {VOCE NAO ESTA CARREGANDO.} CORDA}
		{{PEGUE LENCOL} {VOCE NAO VE ISSO AQUI.} CORDA}
		{XYZ {COMANDO AINDA NAO DISPONIVEL.} CORDA}
		{<FULL> {LIMITE: 30 LETRAS OU ESPACOS.} CORDA}
		{<ENTER> {COMANDO AINDA NAO DISPONIVEL.} CORDA}
		{O {VOCE ESTA JUNTO AS GRADES.} CORDA}
		{{JOGUE CORDA} {NADA ACONTECEU.} CORDA}
		{{PUXE CORDA} {NADA ACONTECEU.} CORDA}
		{{ABRA GRADES CHAVE} {VOCE NAO VE ISSO AQUI.} CORDA}
		{{PECA COMIDA GUARDA} {O GUARDA TROUXE COMIDA} CORDA}
		{{PECA COMIDA GUARDA} {O GUARDA NAO ESTA AQUI.} CORDA}
		{{PEGUE COMIDA} {PEGOU.} CORDA+COMIDA}
		{{AMARRE CORDA GRADES} {CORDA AMARRADA NAS GRADES.} CORDA+COMIDA}
		{{JOGUE CORDA} {A CORDA TOCOU EM ALGO.} CORDA+COMIDA}
		{{PUXE CORDA} {A CHAVE VEIO COM A CORDA!} CORDA+COMIDA+CHAVE}
		{{PUXE CORDA} {NADA ACONTECEU.} CORDA+COMIDA+CHAVE}
		{{SOLTE CHAVE} {DEIXOU AQUI.} CORDA+COMIDA}
		{L {VOCE ESTA EM SUA CELA.} CORDA+COMIDA}
		{{PEGUE CHAVE} {VOCE NAO VE ISSO AQUI.} CORDA+COMIDA}
		{O {VOCE ESTA JUNTO AS GRADES.} CORDA+COMIDA}
		{{PEGUE CHAVE} {PEGOU.} CORDA+COMIDA+CHAVE}
		{{ABRA GRADES CHAVE} {AS GRADES ABRIRAM!} CORDA+COMIDA+CHAVE}
		{<LEFT> {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{N {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R063}
		{S {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{S {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R091}
		{N {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{O {UMA PAREDE BLOQUEIA A PASSAGEM.} CORDA+COMIDA+CHAVE}
		{{SOLTE COMIDA} {DEIXOU AQUI.} CORDA+CHAVE}
		{L {VOCE ESTA JUNTO AS GRADES.} CORDA+CHAVE}
		{{PEGUE COMIDA} {VOCE NAO VE ISSO AQUI.} CORDA+CHAVE}
		{O {VOCE ESTA NO CORREDOR.} CORDA+CHAVE}
		{OLHE {VOCE ESTA NO CORREDOR.} CORDA+CHAVE}
		{{PEGUE COMIDA} {PEGOU.} CORDA+COMIDA+CHAVE}
		{<RIGHT> {VOCE ESTA JUNTO AS GRADES.} CORDA+COMIDA+CHAVE}
		{L {VOCE ESTA EM SUA CELA.} CORDA+COMIDA+CHAVE}
		{O {VOCE ESTA JUNTO AS GRADES.} CORDA+COMIDA+CHAVE}
		{O {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{N {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R063}
		{N {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R049}
		{L {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R050}
		{L {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R051}
		{L {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R052}
		{S {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R066}
		{O {AS GRADES IMPEDEM A PASSAGEM.} CORDA+COMIDA+CHAVE R066}
		{{ABRA GRADES CHAVE} {AS GRADES ABRIRAM!} CORDA+COMIDA+CHAVE R066}
		{{SOLTE CHAVE} {DEIXOU AQUI.} CORDA+COMIDA R066}
		{O {VOCE ESTA NA SALA} CORDA+COMIDA R065}
		{O {VOCE ESTA NA CELA DO PRESO.} CORDA+COMIDA R064}
		{OLHE {VOCE ESTA NA CELA DO PRESO.} CORDA+COMIDA R064}
		{{PEGUE COBERTOR} {PEGOU.} CORDA+COMIDA+COBERTOR R064}
		{{SOLTE COBERTOR} {DEIXOU AQUI.} CORDA+COMIDA R064}
		{OLHE {VOCE ESTA NA CELA DO PRESO.} CORDA+COMIDA R064}
		{{PEGUE COBERTOR} {PEGOU.} CORDA+COMIDA+COBERTOR R064}
		{{DE COMIDA PRESIDIARIO} {O PRESIDIARIO ACEITOU A COMIDA} CORDA+COBERTOR+DINHEIRO R064}
		{OLHE {VOCE ESTA NA CELA DO PRESO.} CORDA+COBERTOR+DINHEIRO R064}
		{{DE COMIDA PRESIDIARIO} {O PRESIDIARIO JA AJUDOU VOCE.} CORDA+COBERTOR+DINHEIRO R064}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R065}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R066}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R052}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R038}
		{N {VOCE ESTA JUNTO A SERRA.} CORDA+COBERTOR+DINHEIRO R024}
		{{PEGUE SERRA} {PEGOU.} CORDA+COBERTOR+DINHEIRO+SERRA R024}
		{{SOLTE SERRA} {DEIXOU AQUI.} CORDA+COBERTOR+DINHEIRO R024}
		{{PEGUE SERRA} {PEGOU.} CORDA+COBERTOR+DINHEIRO+SERRA R024}
		{{COLOQUE SERRA TOMADA} {NAO HA TOMADA AQUI.} CORDA+COBERTOR+DINHEIRO+SERRA R024}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R038}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R052}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R051}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R050}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R049}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R063}
		{S {VOCE ESTA NO CORREDOR.} CORDA+COBERTOR+DINHEIRO+SERRA}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R091}
		{L {UM GUARDA BLOQUEIA A PASSAGEM SUL.} CORDA+COBERTOR+DINHEIRO+SERRA R092}
		{L {ESSA SALA AINDA NAO ESTA PRONTA.} CORDA+COBERTOR+DINHEIRO+SERRA R092}
		{S {O GUARDA IMPEDE A PASSAGEM.} CORDA+COBERTOR+DINHEIRO+SERRA R092}
		{{DE DINHEIRO GUARDA} {O GUARDA DEIXOU VOCE PASSAR.} CORDA+COBERTOR+SERRA R092}
		{{DE DINHEIRO GUARDA} {VOCE JA PAGOU O GUARDA.} CORDA+COBERTOR+SERRA R092}
		{OLHE {A PASSAGEM SUL ESTA ABERTA.} CORDA+COBERTOR+SERRA R092}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA R106}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA R105}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA R104}
		{{PEGUE LANTERNA} {PEGOU.} CORDA+COBERTOR+SERRA+LANTERNA R104}
		{{SOLTE LANTERNA} {DEIXOU AQUI.} CORDA+COBERTOR+SERRA R104}
		{{PEGUE LANTERNA} {PEGOU.} CORDA+COBERTOR+SERRA+LANTERNA R104}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R105}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R106}
		{N {A PASSAGEM SUL ESTA ABERTA.} CORDA+COBERTOR+SERRA+LANTERNA R092}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R091}
		{N {VOCE ESTA NO CORREDOR.} CORDA+COBERTOR+SERRA+LANTERNA}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R063}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R049}
		{N {VOCE ESTA JUNTO A UMA PORTA TRANCADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{N {A PORTA ESTA TRANCADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{LIGUE SERRA} {COLOQUE A SERRA NA TOMADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{CORTE PORTA SERRA} {LIGUE A SERRA PRIMEIRO.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{COLOQUE SERRA TOMADA} {A SERRA ESTA NA TOMADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{LIGUE SERRA} {A SERRA ESTA LIGADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{CORTE PORTA SERRA} {A PORTA CAIU EM PEDACOS.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{CORTE PORTA SERRA} {A PORTA JA ESTA ABERTA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{SOLTE SERRA} {DEIXOU AQUI.} CORDA+COBERTOR+LANTERNA R035}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+LANTERNA R021}
		{S {A PORTA FOI CORTADA.} CORDA+COBERTOR+LANTERNA R035}
	}
} else {
	set steps {
		{N {A WALL BLOCKS THE WAY.} EMPTY}
		{S {A WALL BLOCKS THE WAY.} EMPTY}
		{E {A WALL BLOCKS THE WAY.} EMPTY}
		{W {YOU ARE BY THE BARS.} EMPTY}
		{N {A WALL BLOCKS THE WAY.} EMPTY}
		{S {A WALL BLOCKS THE WAY.} EMPTY}
		{W {THE BARS BLOCK YOUR WAY.} EMPTY}
		{<LEFT> {THE BARS BLOCK YOUR WAY.} EMPTY}
		{E {YOU ARE IN YOUR CELL.} EMPTY}
		{<BACKSPACE> {THE BED CANNOT BE MOVED.} EMPTY}
		{{EXAMINE BED} {THE BED IS MADE OF BRICKS.} EMPTY}
		{{TAKE SHEET} {TAKEN.} SHEET}
		{{TAKE SHEET} {YOU ALREADY HAVE IT.} SHEET}
		{{LEAVE SHEET} {LEFT HERE.} EMPTY}
		{{TEAR SHEET} {THE SHEET IS NOW STRIPES.} STRIPES}
		{{TIE STRIPES} {THE STRIPES BECAME A ROPE.} ROPE}
		{{LEAVE ROPE} {LEFT HERE.} EMPTY}
		{LOOK {YOU ARE IN YOUR CELL.} EMPTY}
		{{TAKE ROPE} {TAKEN.} ROPE}
		{{LEAVE STRIPES} {YOU ARE NOT CARRYING IT.} ROPE}
		{{TAKE SHEET} {YOU CANNOT SEE IT HERE.} ROPE}
		{XYZ {COMMAND NOT AVAILABLE YET.} ROPE}
		{<FULL> {LIMIT: 30 LETTERS OR SPACES.} ROPE}
		{<ENTER> {COMMAND NOT AVAILABLE YET.} ROPE}
		{W {YOU ARE BY THE BARS.} ROPE}
		{{THROW ROPE} {NOTHING HAPPENED.} ROPE}
		{{PULL ROPE} {NOTHING HAPPENED.} ROPE}
		{{OPEN BARS KEYS} {YOU CANNOT SEE IT HERE.} ROPE}
		{{ASK FOOD OFFICER} {THE OFFICER BROUGHT FOOD} ROPE}
		{{ASK FOOD OFFICER} {THE OFFICER IS NOT HERE.} ROPE}
		{{TAKE FOOD} {TAKEN.} ROPE+FOOD}
		{{TIE ROPE BARS} {THE ROPE IS TIED TO THE BARS.} ROPE+FOOD}
		{{THROW ROPE} {THE ROPE TOUCHED SOMETHING.} ROPE+FOOD}
		{{PULL ROPE} {THE KEYS CAME WITH THE ROPE!} ROPE+FOOD+KEYS}
		{{PULL ROPE} {NOTHING HAPPENED.} ROPE+FOOD+KEYS}
		{{LEAVE KEYS} {LEFT HERE.} ROPE+FOOD}
		{E {YOU ARE IN YOUR CELL.} ROPE+FOOD}
		{{TAKE KEYS} {YOU CANNOT SEE IT HERE.} ROPE+FOOD}
		{W {YOU ARE BY THE BARS.} ROPE+FOOD}
		{{TAKE KEYS} {TAKEN.} ROPE+FOOD+KEYS}
		{{OPEN BARS KEYS} {THE BARS ARE OPEN!} ROPE+FOOD+KEYS}
		{<LEFT> {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{N {YOU ARE IN ROOM} ROPE+FOOD+KEYS R063}
		{S {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{S {YOU ARE IN ROOM} ROPE+FOOD+KEYS R091}
		{N {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{W {A WALL BLOCKS THE WAY.} ROPE+FOOD+KEYS}
		{{LEAVE FOOD} {LEFT HERE.} ROPE+KEYS}
		{E {YOU ARE BY THE BARS.} ROPE+KEYS}
		{{TAKE FOOD} {YOU CANNOT SEE IT HERE.} ROPE+KEYS}
		{W {YOU ARE IN THE CORRIDOR.} ROPE+KEYS}
		{LOOK {YOU ARE IN THE CORRIDOR.} ROPE+KEYS}
		{{TAKE FOOD} {TAKEN.} ROPE+FOOD+KEYS}
		{<RIGHT> {YOU ARE BY THE BARS.} ROPE+FOOD+KEYS}
		{E {YOU ARE IN YOUR CELL.} ROPE+FOOD+KEYS}
		{W {YOU ARE BY THE BARS.} ROPE+FOOD+KEYS}
		{W {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{N {YOU ARE IN ROOM} ROPE+FOOD+KEYS R063}
		{N {YOU ARE IN ROOM} ROPE+FOOD+KEYS R049}
		{E {YOU ARE IN ROOM} ROPE+FOOD+KEYS R050}
		{E {YOU ARE IN ROOM} ROPE+FOOD+KEYS R051}
		{E {YOU ARE IN ROOM} ROPE+FOOD+KEYS R052}
		{S {YOU ARE IN ROOM} ROPE+FOOD+KEYS R066}
		{W {THE BARS BLOCK YOUR WAY.} ROPE+FOOD+KEYS R066}
		{{OPEN BARS KEYS} {THE BARS ARE OPEN!} ROPE+FOOD+KEYS R066}
		{{LEAVE KEYS} {LEFT HERE.} ROPE+FOOD R066}
		{W {YOU ARE IN ROOM} ROPE+FOOD R065}
		{W {YOU ARE IN THE INMATE'S CELL.} ROPE+FOOD R064}
		{LOOK {YOU ARE IN THE INMATE'S CELL.} ROPE+FOOD R064}
		{{TAKE BLANKET} {TAKEN.} ROPE+FOOD+BLANKET R064}
		{{LEAVE BLANKET} {LEFT HERE.} ROPE+FOOD R064}
		{LOOK {YOU ARE IN THE INMATE'S CELL.} ROPE+FOOD R064}
		{{TAKE BLANKET} {TAKEN.} ROPE+FOOD+BLANKET R064}
		{{GIVE FOOD PRISONER} {THE INMATE TOOK THE FOOD} ROPE+BLANKET+MONEY R064}
		{LOOK {YOU ARE IN THE INMATE'S CELL.} ROPE+BLANKET+MONEY R064}
		{{GIVE FOOD PRISONER} {THE INMATE ALREADY HELPED YOU.} ROPE+BLANKET+MONEY R064}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R065}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R066}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R052}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R038}
		{N {YOU ARE BY THE SAW.} ROPE+BLANKET+MONEY R024}
		{{TAKE SAW} {TAKEN.} ROPE+BLANKET+MONEY+SAW R024}
		{{LEAVE SAW} {LEFT HERE.} ROPE+BLANKET+MONEY R024}
		{{TAKE SAW} {TAKEN.} ROPE+BLANKET+MONEY+SAW R024}
		{{PUT SAW OUTLET} {THERE IS NO OUTLET HERE.} ROPE+BLANKET+MONEY+SAW R024}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R038}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R052}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R051}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R050}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R049}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R063}
		{S {YOU ARE IN THE CORRIDOR.} ROPE+BLANKET+MONEY+SAW}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R091}
		{E {A GUARD BLOCKS THE SOUTH PASSAGE.} ROPE+BLANKET+MONEY+SAW R092}
		{E {THIS ROOM IS NOT READY YET.} ROPE+BLANKET+MONEY+SAW R092}
		{S {THE GUARD BLOCKS YOUR WAY.} ROPE+BLANKET+MONEY+SAW R092}
		{{GIVE MONEY OFFICER} {THE GUARD LET YOU PASS.} ROPE+BLANKET+SAW R092}
		{{GIVE MONEY OFFICER} {YOU ALREADY PAID THE GUARD.} ROPE+BLANKET+SAW R092}
		{LOOK {THE SOUTH PASSAGE IS OPEN.} ROPE+BLANKET+SAW R092}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+SAW R106}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+SAW R105}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+SAW R104}
		{{TAKE FLASHLIGHT} {TAKEN.} ROPE+BLANKET+SAW+FLASHLIGHT R104}
		{{LEAVE FLASHLIGHT} {LEFT HERE.} ROPE+BLANKET+SAW R104}
		{{TAKE FLASHLIGHT} {TAKEN.} ROPE+BLANKET+SAW+FLASHLIGHT R104}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R105}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R106}
		{N {THE SOUTH PASSAGE IS OPEN.} ROPE+BLANKET+SAW+FLASHLIGHT R092}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R091}
		{N {YOU ARE IN THE CORRIDOR.} ROPE+BLANKET+SAW+FLASHLIGHT}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R063}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R049}
		{N {YOU ARE BY A LOCKED DOOR.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{N {THE DOOR IS LOCKED.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{TURN ON SAW} {CONNECT THE SAW FIRST.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{CUT DOOR SAW} {TURN ON THE SAW FIRST.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{PUT SAW OUTLET} {THE SAW IS CONNECTED.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{TURN ON SAW} {THE SAW IS ON.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{CUT DOOR SAW} {THE DOOR FELL APART.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{CUT DOOR SAW} {THE DOOR IS ALREADY OPEN.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{LEAVE SAW} {LEFT HERE.} ROPE+BLANKET+FLASHLIGHT R035}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+FLASHLIGHT R021}
		{S {THE DOOR IS CUT OPEN.} ROPE+BLANKET+FLASHLIGHT R035}
	}
}

after time 5 {type_via_keybuf "\r"}
after time 30 {
	if {$::case eq "en"} {press 8 0x80}
	after time 2 {press 7 0x80}
}
after time 36 {press 7 0x80}
after time 60 {press 8 0x01}
after time 74 start_game
after time 600 {fail "tempo limite"}
