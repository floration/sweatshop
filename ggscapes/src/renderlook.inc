    // renderlook.inc - part of Renderer: the sun's four shadow maps, and what is done to a finished scene before it is developed. Which of it,
    // and how much, is in looks.h; nothing of this runs for thumbnails, exports or styles.
    static const int SUNMAP = 2048, MAX_CAST = 160000, TIMES = 5;
    VkPipeline pCast, pCastLand, pCastBlocks, pAo, pGlow, pMix, pTaa;
    Img sunMap, aoI, glowI[4], raysI, mixI, hist[2];
    VkSampler compare;
    Buf castUbo[RES], castInst[RES], wasUbo[RES];
    VkDescriptorSet dsCast[RES][4], dsAo, dsGlow[4], dsRays, dsMix, dsTaa[RES][2], dsPostMix, dsPostHist[2];
    VkDescriptorSetLayout dslPass;
    VkPipelineLayout plPass;
    VkQueryPool times;
    int lookGen, histAt, histN, lookNo;
    bool lookTaa, timing, timed[RES];
    float jit[2], wasVp[16], gpuMs[TIMES]; // milliseconds: shadows, scene, passes, developing, all of it
    double wasCam[3];
    struct SunMap { // what one of the maps shows right now: the coarse ones are only drawn again every few frames
        bool ok;
        double at[3];
        vec3 L;
        float R;
        size_t key;
        int age;
    } maps[4];
    u32 castIn[4]; // triangles in each
    u32 castTris;
    Ubo last; // what went into the buffer for this frame

    void lookInit() {
        VkDescriptorSetLayoutBinding b[9];
        for (u32 i = 0; i < 9; i++) b[i] = { i, i < 8 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 9;
        dl.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPass));
        const VkDescriptorSetLayout two[2] = { dslScene, dslPass };
        VkPushConstantRange r = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64 };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
        li.setLayoutCount = 2;
        li.pSetLayouts = two;
        li.pushConstantRangeCount = 1;
        li.pPushConstantRanges = &r;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plPass));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
        sm.compareEnable = VK_TRUE;
        sm.compareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
        VKC(vkCreateSampler(dev, &sm, 0, &compare));
        VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
        qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qi.queryCount = RES * TIMES;
        VKC(vkCreateQueryPool(dev, &qi, 0, &times));
        sunMap = makeImg(SUNMAP * 2, SUNMAP * 2, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        now([&](VkCommandBuffer c) { bar(c, sunMap.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT); });
        for (int i = 0; i < RES; i++) {
            castUbo[i] = makeBuf(uboStep() * 4, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
            castInst[i] = makeBuf((VkDeviceSize)MAX_CAST * sizeof(Inst), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true, false, true);
            wasUbo[i] = makeBuf(80, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
            for (VkDescriptorSet& s : dsCast[i]) s = newSet(dslScene);
            for (VkDescriptorSet& s : dsTaa[i]) s = newSet(dslPass);
        }
        dsAo = newSet(dslPass);
        dsRays = newSet(dslPass);
        dsMix = newSet(dslPass);
        for (VkDescriptorSet& s : dsGlow) s = newSet(dslPass);
        dsPostMix = newSet(dslTex);
        for (VkDescriptorSet& s : dsPostHist) s = newSet(dslTex);
#define SPV(n) shaderCode(n).p, shaderCode(n).bytes
        pCast = makePipe(SPV(SH_MESH_V), SPV(SH_SHADOW_F), plScene, true, true, false, 1, 2);
        pCastLand = makePipe(SPV(SH_TERRAIN_V), 0, 0, plScene, true, true, false, 0, 2);
        pCastBlocks = makePipe(SPV(SH_VOXEL_V), 0, 0, plScene, true, true, false, 0, 2);
        pAo = makePipe(SPV(SH_FULL_V), SPV(SH_AO_F), plPass, false, false, false, 0, 1);
        pGlow = makePipe(SPV(SH_FULL_V), SPV(SH_GLOW_F), plPass, false, false, false, 0, 1);
        pMix = makePipe(SPV(SH_FULL_V), SPV(SH_MIX_F), plPass, false, false, false, 0, 1);
        pTaa = makePipe(SPV(SH_FULL_V), SPV(SH_TAA_F), plPass, false, false, false, 0, 1);
#undef SPV
        lookGen = -1;
    }
    VkDeviceSize uboStep() const { const VkDeviceSize a = tmax((VkDeviceSize)16, props.limits.minUniformBufferOffsetAlignment); return (sizeof(Ubo) + a - 1) / a * a; }
    void passSet(VkDescriptorSet s, std::initializer_list<std::pair<VkImageView, VkSampler>> t, VkBuffer was) {
        int i = 0;
        for (auto& e : t) setTex(s, i++, e.first, e.second);
        for (; i < 8; i++) setTex(s, i, earth[0].v, linear);
        VkDescriptorBufferInfo bi = { was, 0, 80 };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        w.dstSet = s;
        w.dstBinding = 8;
        w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        w.pBufferInfo = &bi;
        vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
    }
    static int part(int x, int d) { return tmax(1, (x + d - 1) / d); }
    void sizeLook(bool taa) {
        if (lookGen == view.gen && (lookTaa || !taa)) return;
        VKC(vkDeviceWaitIdle(dev));
        const VkImageUsageFlags U = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        auto img = [&](Img& m, int d) {
            freeImg(m);
            m = makeImg(part(view.w, d), part(view.h, d), SF, U, VK_IMAGE_ASPECT_COLOR_BIT);
        };
        img(aoI, 2);
        for (int i = 0; i < 4; i++) img(glowI[i], 4 << i);
        img(raysI, 4);
        img(mixI, 1);
        for (Img& h : hist) {
            freeImg(h);
            if (taa) img(h, 1);
        }
        const VkBuffer w = wasUbo[0].b;
        passSet(dsAo, { { view.depth.v, nearest } }, w);
        for (int i = 0; i < 4; i++) passSet(dsGlow[i], { { i ? glowI[i - 1].v : view.color.v, linear }, { view.depth.v, nearest } }, w);
        passSet(dsRays, { { glowI[0].v, linear } }, w);
        passSet(dsMix, { { view.color.v, linear }, { view.depth.v, nearest }, { aoI.v, nearest }, { glowI[0].v, linear }, { glowI[1].v, linear }, { glowI[2].v, linear }, { glowI[3].v, linear }, { raysI.v, linear } }, w);
        for (int k = 0; k < 2; k++) {
            setTex(dsPostMix, k, mixI.v, nearest);
            if (!taa) continue;
            for (int i = 0; i < RES; i++) passSet(dsTaa[i][k], { { mixI.v, nearest }, { view.depth.v, nearest }, { hist[1 - k].v, linear } }, wasUbo[i].b);
            for (int b = 0; b < 2; b++) setTex(dsPostHist[k], b, hist[k].v, nearest);
        }
        lookGen = view.gen;
        lookTaa = taa;
        histN = 0;
    }
    void stamp(VkCommandBuffer c, int res, int i) {
        if (timing) vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, times, res * TIMES + i);
    }
    void readTimes(int res) { // of the frame that was drawn with these buffers before
        if (!timed[res]) return;
        u64 t[TIMES];
        if (vkGetQueryPoolResults(dev, times, res * TIMES, TIMES, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) != VK_SUCCESS) return;
        for (int i = 0; i < TIMES; i++) gpuMs[i] = (float)((i < TIMES - 1 ? t[i + 1] - t[i] : t[TIMES - 1] - t[0]) * (double)props.limits.timestampPeriod * 1e-6);
    }

    // ---- shadows
    // Where the maps lie and which are drawn this time. They move in whole points, or every edge would crawl along with you.
    void aimSun(FrameDesc& f, size_t key) const {
        const vec3 L = norm(f.sun), X = norm(cross(fabsf(L.y) < .95f ? V(0, 1, 0) : V(1, 0, 0), L)), Y = cross(L, X);
        f.sunL = L, f.sunX = X, f.sunY = Y;
        f.castKey = key;
        f.castMask = 0;
        auto& sunC = f.sunC;
        auto& sunD = f.sunD;
        const double at[3] = { (double)f.view.cam.x + f.walkX, f.view.cam.y, (double)f.view.cam.z + f.walkZ };
        static const int EVERY[4] = { 1, 2, 4, 8 };
        for (int k = 0; k < 4; k++) {
            const float R = f.reachOf(k);
            const SunMap& m = maps[k];
            double off = 0; // how far its middle is from where it should be by now
            for (int i = 0; i < 3; i++) off += fabs(m.at[i] - at[i] - (&f.view.f.x)[i] * R * .58);
            if (m.ok && m.key == key && m.R == R && dot(m.L, L) > .999999f && off < R * .25 && m.age + 1 < EVERY[k]) {
                for (int i = 0; i < 3; i++) sunC[k][i] = (float)(m.at[i] - at[i]);
                sunC[k][3] = R;
                sunD[k] = R * 1.5f + 700 * tmin(1.0f, f.shadeSize);
                continue;
            }
            f.castMask |= 1 << k;
            vec3 c = f.view.f * (R * .58f);
            const double T = 2.0 * R / SUNMAP;
            for (const vec3& e : { X, Y }) {
                const double a = at[0] * e.x + at[1] * e.y + at[2] * e.z + dot(c, e);
                c += e * (float)(floor(a / T) * T - a);
            }
            sunC[k][0] = c.x, sunC[k][1] = c.y, sunC[k][2] = c.z, sunC[k][3] = R;
            sunD[k] = R * 1.5f + 700 * tmin(1.0f, f.shadeSize);
        }
    }
    void shadows(VkCommandBuffer c, int res, const FrameDesc& f) {
        castTris = 0;
        const auto& sunC = f.sunC;
        const auto& sunD = f.sunD;
        const vec3 sunX = f.sunX, sunY = f.sunY, sunL = f.sunL;
        bar(c, sunMap.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        da.imageView = sunMap.v;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = f.castMask == 15 ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent = { (u32)SUNMAP * 2, (u32)SUNMAP * 2 };
        ri.layerCount = 1;
        ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        Inst* ip = (Inst*)castInst[res].p;
        u32 at = 0;
        VkDeviceSize zero = 0;
        std::vector<int> head(lib().m.size(), -1), next(f.cast.size()), used;
        const double here[3] = { (double)f.view.cam.x + f.walkX, f.view.cam.y, (double)f.view.cam.z + f.walkZ };
        for (int k = 0; k < 4; k++) {
            maps[k].age++;
            if (!(f.castMask >> k & 1)) continue;
            const vec3 C = V(sunC[k][0], sunC[k][1], sunC[k][2]);
            const float R = sunC[k][3], D = sunD[k];
            static const int FIRST[4] = { 0, 0, 1, 3 }; // so that never two of the coarse ones come in the same frame
            maps[k] = { true, { here[0] + C.x, here[1] + C.y, here[2] + C.z }, sunL, R, f.castKey, f.castMask == 15 ? FIRST[k] : 0 };
            castIn[k] = castTris;
            if (f.castMask != 15) {
                VkClearAttachment ca = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, {} };
                VkClearRect cr = { { { (k & 1) * SUNMAP, (k >> 1) * SUNMAP }, { (u32)SUNMAP, (u32)SUNMAP } }, 0, 1 };
                vkCmdClearAttachments(c, 1, &ca, 1, &cr);
            }
            Ubo u = last;
            memset(u.vp, 0, sizeof u.vp);
            const float *x = &sunX.x, *y = &sunY.x, *l = &sunL.x;
            for (int i = 0; i < 3; i++) u.vp[i * 4] = x[i] / R, u.vp[i * 4 + 1] = y[i] / R, u.vp[i * 4 + 2] = l[i] / (2 * D);
            u.vp[12] = -dot(C, sunX) / R, u.vp[13] = -dot(C, sunY) / R, u.vp[14] = .5f - dot(C, sunL) / (2 * D), u.vp[15] = 1;
            u.misc[1] = 0; // wires as thin as they are
            memcpy(castUbo[res].p + uboStep() * k, &u, sizeof u);
            port(c, (k & 1) * SUNMAP, (k >> 1) * SUNMAP, SUNMAP, SUNMAP);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsCast[res][k], 0, 0);
            used.clear();
            for (size_t i = 0; i < f.cast.size(); i++) {
                const FrameDesc::Cast& a = f.cast[i];
                if (!(a.maps >> k & 1)) continue;
                const int m = k >= 1 ? a.far_ : a.mesh;
                if (head[m] < 0) used.push_back(m);
                next[i] = head[m];
                head[m] = (int)i;
            }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pCast);
            VkBuffer on = VK_NULL_HANDLE;
            for (int m : used) {
                u32 count = lib().m[m].count, first = lib().m[m].first, n = 0;
                VkBuffer from = verts.b;
                bool ok = true;
                if (lib().m[m].grown) {
                    ok = m < (int)held.size() && held[m].on;
                    if (ok) count = held[m].count, first = held[m].first, from = grown.b;
                }
                for (int i = head[m]; i >= 0; i = next[i])
                    if (ok && at + n < (u32)MAX_CAST) memcpy((void*)(ip + at + n++), &f.cast[i].in, sizeof(Inst));
                head[m] = -1;
                if (!n || !count) continue;
                if (from != on) vkCmdBindVertexBuffers(c, 0, 1, &from, &zero);
                on = from;
                vkCmdDraw(c, count, n, first, at);
                at += n;
                castTris += count / 3 * n;
            }
            vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
            for (const FrameDesc::LandCast& q : f.landCast) {
                if (!f.inSun(k, q.rel, sqrtf(2 * q.half * q.half + q.tall * q.tall))) continue;
                const bool blocks = q.t.off[1] > 0;
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, blocks ? pCastBlocks : pCastLand);
                vkCmdPushConstants(c, plScene, PC, 0, sizeof q.t, &q.t);
                if (blocks) {
                    const u32 n = (u32)(TILE / q.t.off[1] + .5f), all = n * n * 18 + n * 12;
                    vkCmdDraw(c, all, 1, 0, 0);
                    castTris += all / 3;
                } else {
                    vkCmdDrawIndexed(c, nIndex, 1, 0, 0, 0);
                    castTris += nIndex / 3;
                }
            }
            castIn[k] = castTris - castIn[k];
        }
        vkCmdEndRendering(c);
        bar(c, sunMap.i, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
    }

    // ---- after the scene
    void pass(VkCommandBuffer c, int res, VkPipeline p, VkDescriptorSet s, const Img& to, int w, int h, std::initializer_list<float> ab) {
        float pc[16] = { 1.0f / w, 1.0f / h, 1.0f / view.w, 1.0f / view.h };
        int i = 4;
        for (float x : ab) pc[i++] = x;
        pc[12] = jit[0], pc[13] = jit[1], pc[14] = (float)(lookNo & 63), pc[15] = (float)histN;
        bar(c, to.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        begin(c, to.v, 0, w, h, false);
        const VkDescriptorSet two[2] = { dsScene[res], s };
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPass, 0, 2, two, 0, 0);
        vkCmdPushConstants(c, plPass, PC, 0, sizeof pc, pc);
        vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdEndRendering(c);
        bar(c, to.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    void jitter(const FrameDesc& f) { // before the scene: a little to the side, another way each time
        jit[0] = jit[1] = 0;
        lookNo = f.lk.taa ? lookNo + 1 : 0;
        if (!f.lk.taa) return;
        auto halton = [](int i, int b) {
            float r = 0, k = 1;
            for (; i; i /= b) k /= b, r += k * (i % b);
            return r;
        };
        jit[0] = (halton(lookNo % 16 + 1, 2) - .5f) * 2 / view.w;
        jit[1] = (halton(lookNo % 16 + 1, 3) - .5f) * 2 / view.h;
    }
    VkDescriptorSet looks(VkCommandBuffer c, int res, const FrameDesc& f) { // what is to be developed
        const float* K = f.lk.v;
        bar(c, view.depth.i, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
        const int W2 = part(view.w, 2), H2 = part(view.h, 2);
        auto blank = [&](const Img& m) { bar(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL); };
        if (K[LK_AO] > 0) pass(c, res, pAo, dsAo, aoI, W2, H2, { 0, K[LK_AOSIZE] });
        else blank(aoI);
        // the sun's rays: only where it stands in the picture or a little beside it
        const float ahead = dot(f.sun, f.view.f), sx = dot(f.sun, f.view.r) / f.view.tx, sy = -dot(f.sun, f.view.u) / f.view.ty, up = f.surf.shape >= 0 ? 0 : f.sun.y * -f.side;
        float rays = K[LK_RAYS] * smooth(.05f, .35f, ahead) * smooth(-.02f, .05f, up) * (1 - f.night) * tmin(1.0f, f.sunStrength);
        if (f.cave[0][0] > .5f || f.haze > 9e5f) rays = 0;
        const bool glow = K[LK_BLOOM] > 0 || rays > .01f;
        for (int i = 0; i < 4; i++)
            if (glow) pass(c, res, pGlow, dsGlow[i], glowI[i], part(view.w, 4 << i), part(view.h, 4 << i), { i ? 1.0f : 0.0f });
            else blank(glowI[i]);
        if (rays > .01f) pass(c, res, pGlow, dsRays, raysI, part(view.w, 4), part(view.h, 4), { 2, 0, 0, 0, sx / ahead * .5f + .5f, sy / ahead * .5f + .5f });
        else blank(raysI);
        pass(c, res, pMix, dsMix, mixI, view.w, view.h, { K[LK_AO], glow ? K[LK_BLOOM] : 0, rays > .01f ? rays : 0, last.lk2[0], f.pal[7].x, f.pal[7].y, f.pal[7].z });
        if (!f.lk.taa) return dsPostMix;
        const double at[3] = { (double)f.view.cam.x + f.walkX, f.view.cam.y, (double)f.view.cam.z + f.walkZ };
        float was[20];
        memcpy(was, wasVp, sizeof wasVp);
        for (int i = 0; i < 3; i++) was[16 + i] = (float)(at[i] - wasCam[i]);
        if (fabsf(was[16]) + fabsf(was[17]) + fabsf(was[18]) > 60) histN = 0;
        was[19] = histN ? 1.0f : 0.0f;
        memcpy(wasUbo[res].p, was, sizeof was);
        histAt = 1 - histAt;
        if (!histN) blank(hist[1 - histAt]);
        pass(c, res, pTaa, dsTaa[res][histAt], hist[histAt], view.w, view.h, {});
        histN = tmin(histN + 1, 60);
        memcpy(wasVp, last.vp, sizeof wasVp);
        for (int i = 0; i < 3; i++) { // as it would be without the shift
            const float fw = (&f.view.f.x)[i];
            wasVp[i * 4] -= jit[0] * fw;
            wasVp[i * 4 + 1] -= jit[1] * fw;
            wasCam[i] = at[i];
        }
        return dsPostHist[histAt];
    }
