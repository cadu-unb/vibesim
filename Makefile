# VibeSim — C++20 modules build (GCC 15+).
#
# Module CMIs live in gcm.cache/. Each module interface unit gets an explicit
# rule listing the CMIs it imports, so `make -j` builds in dependency order.

CXX      ?= g++
MODE     ?= release
CXXSTD   := -std=c++23 -fmodules
WARN     := -Wall -Wextra -Wno-missing-field-initializers
ifeq ($(MODE),asan)
  OPT    := -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer
  LDOPT  := -fsanitize=address,undefined
  BUILD  := build/asan
else ifeq ($(MODE),debug)
  OPT    := -O0 -g
  BUILD  := build/debug
else
  OPT    := -O2 -g1 -march=native
  BUILD  := build/release
endif

SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)
IMGUI      := third_party/imgui
INCLUDES   := -I$(IMGUI) -I$(IMGUI)/backends $(SDL_CFLAGS) -Ithird_party
CXXFLAGS   := $(CXXSTD) $(OPT) $(WARN) $(INCLUDES)
# CMIs depend on build flags, so each build mode gets its own module cache.
CMI        := $(BUILD)/gcm.cache
CXXFLAGS   += -fmodule-mapper=$(BUILD)/mapper.txt

# ---- modules: <name> <source> <deps...> -------------------------------------

MOD_vs.value          := src/core/value.cppm        | std
MOD_vs.util           := src/core/util.cppm         | std vs.value
MOD_vs.types    := src/model/types.cppm       | std vs.value vs.util
MOD_vs.registry := src/model/registry.cppm    | std vs.value vs.util vs.types
MOD_vs.model          := src/model/model.cppm       | std vs.value vs.util vs.types vs.registry
MOD_vs.io             := src/io/serializer.cppm     | std vs.model
MOD_vs.sim            := src/sim/sim.cppm           | std vs.model
MOD_vs.route          := src/editor/route.cppm      | std vs.model
MOD_vs.arrange        := src/editor/arrange.cppm    | std vs.model
MOD_vs.editor         := src/editor/editor.cppm     | std vs.model vs.io vs.route vs.arrange
MOD_vs.platform       := src/platform/platform.cppm | std
MOD_vs.render         := src/render/canvas.cppm     | std vs.model
MOD_vs.scene          := src/render/scene.cppm      | std vs.model vs.sim vs.render
MOD_vs.icons          := src/ui/icons.cppm          | std vs.value vs.util vs.types
MOD_vs.ui             := src/ui/ui.cppm             | std vs.model vs.sim vs.editor vs.io vs.render vs.scene vs.icons
MOD_vs.app            := src/app/app.cppm           | std vs.model vs.sim vs.editor vs.io vs.render vs.scene vs.platform vs.ui

CORE_MODS := vs.value vs.util vs.types vs.registry vs.model vs.io vs.sim
GUI_MODS  := vs.route vs.arrange vs.editor vs.platform vs.render vs.scene vs.icons vs.ui vs.app

# module implementation units: <source> | <module CMI it implements>
IMPL_sim  := src/sim/netlist.cpp src/sim/engine.cpp src/sim/simthread.cpp

src_of  = $(word 1,$(MOD_$(1)))
# GCC appends module-mapping rules (with "foo.c++-module" phony names) to .d
# files; keep only the first rule (header + CMI prerequisites).
depfix  = awk '{print} !/\\$$$$/{exit}' $(1).raw > $(1) && rm -f $(1).raw
deps_of = $(wordlist 3,99,$(MOD_$(1)))
cmi     = $(CMI)/$(1).gcm
obj_of  = $(BUILD)/obj/$(subst /,_,$(basename $(1))).o

IMGUI_SRC := $(IMGUI)/imgui.cpp $(IMGUI)/imgui_draw.cpp $(IMGUI)/imgui_tables.cpp \
             $(IMGUI)/imgui_widgets.cpp $(IMGUI)/imgui_demo.cpp \
             $(IMGUI)/backends/imgui_impl_sdl3.cpp $(IMGUI)/backends/imgui_impl_opengl3.cpp
IMGUI_OBJ := $(patsubst $(IMGUI)/%.cpp,$(BUILD)/imgui/%.o,$(IMGUI_SRC))

CORE_OBJ := $(BUILD)/obj/std.o $(foreach m,$(CORE_MODS),$(call obj_of,$(call src_of,$(m)))) \
            $(foreach s,$(IMPL_sim),$(call obj_of,$(s)))
GUI_OBJ  := $(foreach m,$(GUI_MODS),$(call obj_of,$(call src_of,$(m)))) $(call obj_of,src/main.cpp)

BIN := vibesim
ifneq ($(MODE),release)
  BIN := vibesim-$(MODE)
endif

.PHONY: all test bench asan debug clean deps
all: $(BIN)

$(BIN): $(CORE_OBJ) $(GUI_OBJ) $(IMGUI_OBJ)
	$(CXX) $(OPT) $(LDOPT) $^ -o $@ $(SDL_LIBS) -lGL

# module mapper: maps module name -> CMI path for this build mode
$(BUILD)/mapper.txt: Makefile
	@mkdir -p $(BUILD) $(CMI) $(BUILD)/obj
	@{ echo "\$$root $(CMI)"; echo "std std.gcm"; \
	   $(foreach m,$(CORE_MODS) $(GUI_MODS),echo "$(m) $(m).gcm";) } > $@

# std module
$(call cmi,std) $(BUILD)/obj/std.o &: $(BUILD)/mapper.txt
	$(CXX) $(CXXSTD) $(OPT) -fmodule-mapper=$(BUILD)/mapper.txt -fsearch-include-path -c bits/std.cc -o $(BUILD)/obj/std.o

# One rule per module interface: produces both the CMI and the object.
define MODULE_RULE
$(call cmi,$(1)) $(call obj_of,$(call src_of,$(1))) &: $(call src_of,$(1)) $(foreach d,$(call deps_of,$(1)),$(call cmi,$(d))) $(BUILD)/mapper.txt
	@mkdir -p $(BUILD)/obj
	$(CXX) $(CXXFLAGS) -MMD -MF $(call obj_of,$(call src_of,$(1))).d.raw -x c++ -c $(call src_of,$(1)) -o $(call obj_of,$(call src_of,$(1)))
	@$(call depfix,$(call obj_of,$(call src_of,$(1))).d)
endef
$(foreach m,$(CORE_MODS) $(GUI_MODS),$(eval $(call MODULE_RULE,$(m))))

# Implementation units of vs.sim
$(foreach s,$(IMPL_sim),$(call obj_of,$(s))): $(BUILD)/obj/src_sim_%.o: src/sim/%.cpp $(call cmi,vs.sim)
	$(CXX) $(CXXFLAGS) -MMD -MF $@.d.raw -c $< -o $@
	@$(call depfix,$@.d)

$(call obj_of,src/main.cpp): src/main.cpp $(call cmi,vs.app)
	$(CXX) $(CXXFLAGS) -MMD -MF $@.d.raw -c $< -o $@
	@$(call depfix,$@.d)

$(BUILD)/imgui/%.o: $(IMGUI)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) -std=c++20 $(OPT) $(INCLUDES) -c $< -o $@

# ---- tests & bench (headless: core modules only) ----------------------------
$(BUILD)/obj/tests_%.o: tests/%.cpp $(call cmi,vs.sim) $(call cmi,vs.io) $(call cmi,vs.editor)
	$(CXX) $(CXXFLAGS) -MMD -MF $@.d.raw -c $< -o $@
	@$(call depfix,$@.d)

$(BUILD)/test_engine: $(CORE_OBJ) $(BUILD)/obj/tests_test_engine.o
	$(CXX) $(OPT) $(LDOPT) $^ -o $@
$(BUILD)/test_editor: $(CORE_OBJ) $(call obj_of,src/editor/route.cppm) $(call obj_of,src/editor/arrange.cppm) $(call obj_of,src/editor/editor.cppm) $(BUILD)/obj/tests_test_editor.o
	$(CXX) $(OPT) $(LDOPT) $^ -o $@
# vs.icons has no GUI dependency, so its test links like the other headless ones
$(BUILD)/obj/tests_test_icons.o: $(call cmi,vs.icons)
$(BUILD)/test_icons: $(CORE_OBJ) $(call obj_of,src/ui/icons.cppm) $(BUILD)/obj/tests_test_icons.o
	$(CXX) $(OPT) $(LDOPT) $^ -o $@
$(BUILD)/bench: $(CORE_OBJ) $(BUILD)/obj/tests_bench.o
	$(CXX) $(OPT) $(LDOPT) $^ -o $@

test: $(BUILD)/test_engine $(BUILD)/test_editor $(BUILD)/test_icons
	./$(BUILD)/test_engine
	./$(BUILD)/test_editor
	./$(BUILD)/test_icons
bench: $(BUILD)/bench
	./$(BUILD)/bench

asan:
	$(MAKE) MODE=asan test
debug:
	$(MAKE) MODE=debug

clean:
	rm -rf build vibesim vibesim-asan vibesim-debug

FONTS := third_party/fonts
deps:
	@test -d $(IMGUI) || { git clone --depth 1 --branch v1.92.9b-docking https://github.com/ocornut/imgui.git $(IMGUI) && rm -rf $(IMGUI)/.git; }
	@mkdir -p $(FONTS)
	@test -f $(FONTS)/Inter-Regular.ttf || { curl -sSLf -o /tmp/inter.zip https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip && \
	  unzip -oj -q /tmp/inter.zip extras/ttf/Inter-Regular.ttf extras/ttf/Inter-SemiBold.ttf -d $(FONTS) && rm /tmp/inter.zip; }
	@test -f $(FONTS)/JetBrainsMono-Regular.ttf || { curl -sSLf -o /tmp/jbm.zip https://github.com/JetBrains/JetBrainsMono/releases/download/v2.304/JetBrainsMono-2.304.zip && \
	  unzip -oj -q /tmp/jbm.zip fonts/ttf/JetBrainsMono-Regular.ttf -d $(FONTS) && rm /tmp/jbm.zip; }
	@echo "dependencies ready"

-include $(shell find build -name '*.d' 2>/dev/null)
