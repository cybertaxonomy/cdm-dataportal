<?php
/**
 * @file
 * Functions for dealing with CDM entities from the package model.name
 *
 * @copyright
 *   (C) 2007-2015 EDIT
 *   European Distributed Institute of Taxonomy
 *   http://www.e-taxonomy.eu
 *
 *   The contents of this module are subject to the Mozilla
 *   Public License Version 1.1.
 * @see http://www.mozilla.org/MPL/MPL-1.1.html
 *
 * @author
 *   - Andreas Kohlbecker <a.kohlbecker@BGBM.org>
 */

/**
 * @defgroup compose Compose functions
 * @{
 * Functions which are composing Drupal render arays
 *
 * The cdm_dataportal module needs to compose rather complex render arrays from
 * the data returned by the CDM REST service. The compose functions are
 * responsible for creating the render arrays.
 *
 * All these functions are also implementations of the compose_hook()
 * which is used in the proxy_content() function.
 * @}
 */


/**
 * Provides the name render template to be used within the page elements identified the the $renderPath.
 *
 * The render templates arrays contains one or more name render templates to be used within the page elements identified the the
 * renderPath. The renderPath is the key of the subelements whereas the value is the name render template.
 *
 * The render paths used for a cdm_dataportal page can be visualized by supplying the HTTP query parameter RENDER_PATH=1.
 *
 * It will be tried to find  the best matching default RenderTemplate by stripping the dot separated render path
 * element by element. If no matching template is found the DEFAULT will be used:
 *
 * - related_taxon.heterotypicSynonymyGroup.taxon_page_synonymy
 * - related_taxon.heterotypicSynonymyGroup.taxon_page_synonymy
 * - related_taxon.heterotypicSynonymyGroup.taxon_page_synonymy
 *
 * A single render template can be used for multiple render paths. In this case the according key of the render templates
 * array element should be the list of these render paths concatenated by ONLY a comma character without any whitespace.
 *
 * A render template is an associative array. The keys of this array are referring to the keys as defined in the part
 * definitions array.
 * @see get_partDefinition($taxonNameType) for more information
 *
 * The value of the render template element must be set to TRUE in order to let this part being rendered.
 * The namePart, nameAuthorPart and referencePart can also hold an associative array with a single
 * element: array('#uri' => TRUE). The value of the #uri element will be replaced by the according
 * links if the parameters $nameLink or $refenceLink are set.
 *
 * @param string $render_path
 *   The render path can consist of multiple dot separated elements
 *   @see RenderHints::getRenderPath()
 * @param string $nameLink
 *   The link path or URL to be used for name parts if a link is forseen in the template
 *   matching the given $renderPath.
 * @param string $referenceLink
 *   The link path ot URL to be used for nomenclatural reference parts if a link is forseen
 *   in the template matching the given $renderPath.
 * @return array
 *   An associative array, the render template
 */
function get_nameRenderTemplate($render_path, $nameLink = NULL, $referenceLink = NULL) {

  static $split_render_templates = NULL;

  if($split_render_templates == NULL) {
    $render_templates = variable_get(NameRenderConfiguration::CDM_NAME_RENDER_TEMPLATES, NameRenderConfiguration::CDM_NAME_RENDER_TEMPLATES_DEFAULT);
    // needs to be converted to an array
    $render_templates = (object_to_array($render_templates));

    // separate render templates which are combined with a comma
    $split_render_templates = array();
    foreach($render_templates as $key => $template){
      if(strpos($key, ',')){
        foreach(explode(',', $key) as $path){
          $split_render_templates[$path] = $template;
        }
      } else {
        $split_render_templates[$key] = $template;
      }
    }
  }

  // get the base element of the renderPath
  if (($separatorPos = strpos($render_path, '.')) > 0) {
    $renderPath_base = substr($render_path, 0, $separatorPos);
  } else {
    $renderPath_base = $render_path;
  }

  $template = NULL;
  // 1. try to find a template using the render path base element
  if(array_key_exists($renderPath_base, $split_render_templates)){
    $template = (array)$split_render_templates[$renderPath_base];
  }

  // 2. Find best matching default RenderTemplate
  // by stripping the dot separated render path element by element
  // if no matching template is found the DEFAULT will be used.
  while (!is_array($template) && strlen($render_path) > 0) {
    foreach ($split_render_templates as $path => $t) {
      if ($path == $render_path) {
        $template = $t;
        break;
      }
    }
    // shorten by one element
    $render_path = substr($render_path, strrpos($render_path, '.') + 1, strlen($render_path));
  }


  // 3. Otherwise get default RenderTemplate from theme.
  if (!is_array($template)) {
    $template = $split_render_templates['#DEFAULT'];
  }

  // --- set the link uris to the according template fields if they exist
  if(isset($template['nameAuthorPart']) && isset($template['nameAuthorPart']['#uri'])) {
    if ($nameLink) {
      $template['nameAuthorPart']['#uri'] = $nameLink;
    }
    else {
      unset($template['nameAuthorPart']['#uri']);
    }
  }

  if ($nameLink && isset($template['namePart']['#uri'])) {
    $template['namePart']['#uri'] = $nameLink;
  }
  else {
    unset($template['namePart']['#uri']);
  }

  if (isset($template['referencePart']) && is_array($template['referencePart'])) {

    if ($referenceLink && isset($template['referencePart']['#uri'])) {
      $template['referencePart']['#uri'] = $referenceLink;
    }
    else {
      // Jetzt ist unset() sicher, da wir wissen, dass es ein Array ist
      unset($template['referencePart']['#uri']);
    }
  }

  return $template;
}

/**
 * The part definitions define the specific parts of which a rendered taxon name plus additional information will consist.
 *
 * A full taxon name plus additional information can consist of the following elements:
 *
 *   - name: the taxon name inclugin rank nbut without author
 *   - authorTeam:  The authors of a reference, also used in taxon names
 *   - authors:  The authors of a reference, also used in taxon names
 *   - reference: the nomenclatural reference,
 *   - microreference:  Volume, page number etc.
 *   - status:  The nomenclatural status of a name
 *   - description: name descriptions like protologues etc ...
 *
 * These elements are combined in the part definitions array to from the specific parts to be rendered.
 * Usually the following parts are formed:
 *
 * The name "Lapsana communis L., Sp. Pl.: 811. 1753" shall be an example here:
 *  - namePart: the name and rank (in example: "Lapsana communis")
 *  - authorshipPart: the author (in example: "L.")
 *  - nameAuthorPart: the combination of name and author part (in example: "Lapsana communis L.").
 *     This is useful for zoological names where the authorshipPart belongs to the name and both should
 *     be combined when a link to the taxon is rendered.
 *  - referencePart: the nomencaltural reference (in example: "Sp. Pl. 1753")
 *  - microreferencePart: usually the page number (in example ": 811.")
 *  - statusPart: the nomenclatorical status
 *  - descriptionPart:
 *
 * Each set of parts is dedicated to render a specific TaxonName type, the type names are used as keys for the
 * specific parts part definitions:
 *
 *  - BotanicalName
 *  - ZoologicalName
 *  - #DEFAULT:  covers ViralNames and general NonViralNames
 *
 * An example:
 * @code
 * array(
 *    'ZoologicalName' => array(
 *        'namePart' => array('name' => TRUE),
 *        'referencePart' => array('authorTeam' => TRUE),
 *        'microreferencePart' => array('microreference' => TRUE),
 *        'statusPart' => array('status' => TRUE),
 *        'descriptionPart' => array('description' => TRUE),
 *    ),
 *    'BotanicalName' => array(
 *        'namePart' => array(
 *            'name' => TRUE,
 *            'authors' => TRUE,
 *        ),
 *        'referencePart' => array(
 *            'reference' => TRUE,
 *            'microreference' => TRUE,
 *        ),
 *        'statusPart' => array('status' => TRUE),
 *        'descriptionPart' => array('description' => TRUE),
 *    ),
 *  );
 * @endcode
 *
 * @param object $taxonNameType
 *    A cdm TaxonNameType entity
 *
 */
function get_partDefinition($taxonNameType) {

  static $part_definitions = null;
  if (!isset($part_definitions)) {
    $part_definitions = object_to_array(variable_get(NameRenderConfiguration::CDM_PART_DEFINITIONS, NameRenderConfiguration::CDM_PART_DEFINITIONS_DEFAULT));
  }

  $dtype = nameTypeToDTYPE($taxonNameType);
  if (array_key_exists($taxonNameType, $part_definitions)) {
    return $part_definitions[$taxonNameType];
  } else if (array_key_exists($dtype, $part_definitions)) {
    return $part_definitions[$dtype];
  } else {
    return $part_definitions['#DEFAULT']; // covers ViralNames and general NonViralNames
  }

}


/**
 * Renders the markup for a CDM TaxonName instance.
 *
 * The layout of the name representation is configured by the
 * part_definitions and render_templates (see get_partDefinition() and
 * get_nameRenderTemplate())
 *
 * @param $taxon_name_or_taxon_base
 *    A cdm TaxonBase or TaxonName entity
 * @param $name_link
 *    URI to the taxon, the path provided by path_to_taxon() must be processed
 *    by url() before passing to this method
 * @param $reference_link
 *    URI to the reference, the path provided by path_to_reference() must be
 *    processed by url() before passing to this method
 * @param bool $show_taxon_name_annotations
 *    Enable the display of footnotes for annotations on the taxon and name
 *    (default: true)
 * @param bool $is_type_designation
 *    To indicate that the supplied taxon name is a name type designation.
 *    (default: false)
 * @param array $skip_render_template_parts
 *    The render template elements matching these part names will bes skipped.
 *    This parameter should only be used in rare cases like for suppressing
 *    the sec reference of synonyms. Normally the configuration of the
 *    name appearance should only be done via the render templates themselves. (default: [])
 * @param bool $is_invalid
 *   Indicates that this taxon is invalid. In this case the name part will be shown in double quotes.
 *   This is useful when rendering taxon relation ships. (default: false)
 *
 * @return string
 *  The markup for a taxon name.
 */
function render_taxon_or_name($taxon_name_or_taxon_base, $name_link = NULL, $reference_link = NULL,
  $show_taxon_name_annotations = true, $showRegistrations = true, $is_type_designation = false, $skip_render_template_parts = [], $is_invalid = false) {

  $is_doubtful = false;
  $taxon_base = null;
  $nom_status_fkey = null; // FootNoteKey
  $nom_status_additional_source_fkey = null; //FootNoteKey for additional source
  if(isset($taxon_name_or_taxon_base->class) && ($taxon_name_or_taxon_base->class == 'Taxon' || $taxon_name_or_taxon_base->class == 'Synonym')){
    $taxon_base = $taxon_name_or_taxon_base;
    if(isset($taxon_name_or_taxon_base->name) ){
      $taxon_name = $taxon_name_or_taxon_base->name;
    } else {
      $taxon_name = cdm_ws_get(CDM_WS_TAXON . '/$0/name', array($taxon_name_or_taxon_base->uuid));
    }
    $is_doubtful = $taxon_name_or_taxon_base->doubtful;
    // use the TaxonBase.tagged_title so we have the secRef
    $tagged_title = $taxon_name_or_taxon_base->taggedTitle;
  } else {
    // assuming this is a TaxonName
    $taxon_name = $taxon_name_or_taxon_base;
    if(isset($taxon_name->taggedFullTitle)){
        $tagged_title = $taxon_name_or_taxon_base->taggedFullTitle;
    } else if (isset($taxon_name->taggedLabel)){
        $tagged_title = $taxon_name_or_taxon_base->taggedLabel;
    }else {
        $tagged_title = $taxon_name_or_taxon_base->taggedName;
    }
  }


  $renderTemplate = get_nameRenderTemplate(RenderHints::getRenderPath(), $name_link, $reference_link);
  $partDefinition = get_partDefinition($taxon_name->nameType);

  // Apply definitions to template.
  foreach ($renderTemplate as $part => $uri) {

    if (isset($partDefinition[$part])) {
      $renderTemplate[$part] = $partDefinition[$part];
    }
    if (is_array($uri) && isset($uri['#uri'])) {
      $renderTemplate[$part]['#uri'] = $uri['#uri'];
    }
  }

  foreach($skip_render_template_parts as $part){
    unset($renderTemplate[$part]);
  }

  $secref_tagged_text = tagged_text_extract_reference_and_detail($tagged_title);
  $secref_name_inSource_tagged_text = tagged_text_extract_secReference_name_in_source($tagged_title);
  // taxon names will have the nomenclatural reference in the tagged full title:
  $nomref_tagged_text = tagged_text_extract_reference($tagged_title);
  $nom_status_tagged_text = tagged_text_extract_nomstatus($tagged_title);
  $appended_phrase_tagged_text = array(); // this is filled later

  normalize_tagged_text($tagged_title);

  $is_valid_tagged_title =
    isset($tagged_title)
    && is_array($tagged_title)
    && isset($tagged_title[0]->text)
    && is_string($tagged_title[0]->text)
    && $tagged_title[0]->text != ''
    && isset($tagged_title[0]->type);
  $lastAuthorElementString = FALSE;

  $name_encasement = $is_invalid ? '"' : '';
  $doubtful_marker = $is_doubtful ? '?&#8239;' : ''; // 	&#8239; =  NARROW NO-BREAK SPACE
  $doubtful_marker_markup = '';

  if($doubtful_marker){
    $doubtful_marker_markup = '<span class="doubtful">' . $doubtful_marker . '</span>';
    if($tagged_title[0]->text == '?' ){
      // remove the first tagged text element
      unset($tagged_title[0]);
    }
  }

  // split off all appendedPhrase item  from the end of the array (usually there only should  be one)
    if (is_array($tagged_title) && count($tagged_title)>1){
        while($tagged_title[count($tagged_title)-1]->type == "appendedPhrase"){
            $appended_phrase_tagged_text[] = array_pop($tagged_title);
        }
    }


  // Got to use second entry as first one, see ToDo comment below ...
  if ($is_valid_tagged_title) {

    $taggedName = $tagged_title;
    $hasNamePart_with_Authors = isset($renderTemplate['namePart']) && isset($renderTemplate['namePart']['authors']);
    $hasNameAuthorPart_with_Authors = isset($renderTemplate['nameAuthorPart']) && isset($renderTemplate['nameAuthorPart']['authors']);


    if (!(($hasNamePart_with_Authors) || ($hasNameAuthorPart_with_Authors))) {
      // Find author and split off from name.
      // TODO expecting to find the author as the last element.
      /*
      if($taggedName[count($taggedName)- 1]->type == 'authors'){
        $authorTeam = $taggedName[count($taggedName)- 1]->text;
        unset($taggedName[count($taggedName)- 1]);
      }
      */

      // Remove all authors.
      $taggedNameNew = array();
      foreach ($taggedName as $element) {
        if ($element->type != 'authors') {
          $taggedNameNew[] = $element;
        }
        else {
          $lastAuthorElementString = $element->text;
        }
      }
      $taggedName = $taggedNameNew;
      unset($taggedNameNew);
    }
    $name = '<span class="' . $taxon_name->class . '">' . $doubtful_marker_markup . $name_encasement . cdm_tagged_text_to_markup($taggedName) . $name_encasement . '</span>';
  }
  else {
    // use titleCache instead
    $name = '<span class="' . $taxon_name->class . '_titleCache">' . $doubtful_marker_markup . $name_encasement . $taxon_name->titleCache . $name_encasement . '</span>';
  }


  if(isset($appended_phrase_tagged_text[0])){
    $name .= ' <span class="appended-phrase">'. cdm_tagged_text_to_markup($appended_phrase_tagged_text) . '</span>';
  }

  // Fill name into $renderTemplate.
  array_setr('name', $name , $renderTemplate);

  // Fill with authorTeam.
  /*
  if($authorTeam){
    $authorTeamHtml = ' <span class="authorTeam">'.$authorTeam.'</span>';
    array_setr('authorTeam', $authorTeamHtml, $renderTemplate);
  }
  */

  // Fill with reference.
  if (isset($renderTemplate['referencePart']) && !$is_type_designation) {
      $registration_markup ="";

    if ($showRegistrations) {
        $registrations = cdm_ws_get(CDM_WS_NAME, array($taxon_name->uuid, "registrations"));
        $registration_markup = render_registrations($registrations);
        if (isset($renderTemplate['registrationPart']['registration']) && isset_not_empty($registration_markup)){
          $registration_array['#separator'] = ',';
          $registration_array['#html'] = $registration_markup;
          array_setr('registration', $registration_array, $renderTemplate);
        }

    }
    // default separator
    $separator = '';

    // [Eckhard]:"Komma nach dem Taxonnamen ist grundsätzlich falsch,
    // Komma nach dem Autornamen ist überall dort falsch, wo ein "in" folgt."
    if (isset($renderTemplate['referencePart']['reference']) && isset($taxon_name->nomenclaturalSource)) {
      $microreference = $taxon_name->nomenclaturalSource->citationMicroReference;
      if(count($nomref_tagged_text) == 0 && isset($taxon_name->nomenclaturalSource->citation)){
        // drupal message for debugging of #9599
        // drupal_set_message("reference/$0/nomenclaturalCitation' must no longer be used (type: "
        //  . $taxon_name_or_taxon_base->class . (isset($taxon_name_or_taxon_base->type) ? " - " +$taxon_name_or_taxon_base->type : ""  . ")"), "error");
        $citation = cdm_ws_getNomenclaturalReference($taxon_name->nomenclaturalSource->citation->uuid, $microreference);

        // Find preceding element of the reference.
        $precedingKey = get_preceding_contentElementKey('reference', $renderTemplate);
        if (str_beginsWith($citation, ", in")) {
          $citation = substr($citation, 2);
          $separator = ' ';
        }
        elseif (!str_beginsWith($citation, "in") && $precedingKey == 'authors') {
          $separator = ', ';
        } else {
          $separator = ' ';
        }
        $referenceArray['#separator'] = $separator;
        $referenceArray['#html'] = '<span class="reference">' . $citation . '</span>' ;
      } else {
        // this is the case for taxon names
        $referenceArray['#html'] = cdm_tagged_text_to_markup($nomref_tagged_text) ;
      }

      array_setr('reference', $referenceArray, $renderTemplate);
    }

    // If authors have been removed from the name part the last named authorteam
    // should be added to the reference citation, otherwise, keep the separator
    // out of the reference.
    if (isset($renderTemplate['referencePart']['authors']) && $lastAuthorElementString) {
      // If the nomenclaturalReference citation is not included in the
      // reference part but display of the microreference
      // is wanted, append the microreference to the authorTeam.
      $citation = '';
      if (!isset($renderTemplate['referencePart']['reference']) && isset($renderTemplate['referencePart']['microreference'])) {
        $separator = ": ";
        $citation = $taxon_name->nomenclaturalMicroReference;
      }
      $referenceArray['#html'] = ' <span class="reference">' . $lastAuthorElementString . $separator . $citation . '</span>';
      array_setr('authors', $referenceArray, $renderTemplate);
    }
  }

  $is_reference_year = false;
  if (isset($renderTemplate['referenceYearPart']['reference.year'])) {
    if(isset($taxon_name->nomenclaturalSource->citation->datePublished)){
      $referenceArray['#html'] = ' <span class="reference">' . timePeriodToString($taxon_name->nomenclaturalSource->citation->datePublished) . '</span>';
      array_setr('reference.year', $referenceArray, $renderTemplate);
      $is_reference_year = true;
    }
  }

  // Fill with status.
  if(isset($renderTemplate['statusPart']['status'])){
    if (isset($nom_status_tagged_text[0])) {
        $tt_to_markup_options = array('html' => false);
        foreach ($nom_status_tagged_text as &$tt){
         if($tt->type == 'nomStatus'&& isset($tt->entityReference)) {
           $nom_status = cdm_ws_get(CDM_WS_NOMENCLATURALSTATUS, array($tt->entityReference->uuid));
           $nom_status_fkey = handle_nomenclatural_status_as_footnote($nom_status);

           if (isset_not_empty($nom_status->source) ){
               $nom_status_additional_source_fkey = handle_name_relationship_as_footnote($nom_status, false);
           }
           $tt_to_markup_options['html'] = true;
         }
        }
        array_setr(
          'status',
          '<span class="nomenclatural_status">' . cdm_tagged_text_to_markup($nom_status_tagged_text, array('postSeparator'), 'span', $tt_to_markup_options) . '</span>' ,
          $renderTemplate);
    }
  }

  if (isset($renderTemplate['secReferencePart'])){
    if(isset($secref_tagged_text[1])){
      $post_separator_markup = $is_reference_year ? '.': '';
      if(isset($nom_status_tagged_text[count($nom_status_tagged_text) - 1]) && ($nom_status_tagged_text[count($nom_status_tagged_text) - 1]->type ==  'postSeparator')){
        $post_separator_markup = cdm_tagged_text_to_markup(array($nom_status_tagged_text[count($nom_status_tagged_text) - 1 ]));
      };
      $footnote_markup = '';
      $secRef_markup = cdm_tagged_text_to_markup($secref_name_inSource_tagged_text);
        if (isset($taxon_base->secSource) && variable_get(CDM_SYNONYMY_ACCEPTED_TAXON_SEC_FOOTNOTE) == CDM_SEC_WITH_FOOTNOTE ) {
          if (isset_not_empty($taxon_base->secSource->citation)) {
            $footnote_markup .= cdm_reference_markup($taxon_base->secSource->citation);
            if (isset($taxon_base->secSource->citation) && isset($taxon_base->secSource->citationMicroReference)) {
              $footnote_markup .= (isset_not_empty($taxon_base->secSource->citationMicroReference) ? ': <span class="reference_detail">' . $taxon_base->secSource->citationMicroReference . '</span>' : '');
            }
            if ($footnote_markup) {
              $foot_note_key_secRef = FootnoteManager::addNewFootnote(RenderHints::getFootnoteListKey(), $footnote_markup);
            }
          }
        }
        if (isset($taxon_base->secSource) && variable_get(CDM_SYNONYMY_ACCEPTED_TAXON_SEC_FOOTNOTE) == CDM_SEC_INTERNAL_LINK) {

            $icon_link = cdm_internal_link(path_to_reference($taxon_base -> secSource -> citation ->uuid));
            $secRef_markup = l($secRef_markup, path_to_reference($taxon_base -> secSource -> citation ->uuid), array(
                'attributes' => array(
                    "class" => "sec_reference",
                ),
                'absolute' => TRUE,
                'html' => TRUE,
            ));
            $secRef_markup .= $icon_link . '</span>';


        }
      array_setr('secReference',
        $post_separator_markup
          . join('', cdm_tagged_text_values($secref_tagged_text))
          . $secRef_markup, $renderTemplate);
    }
  }

  // Fill with protologues etc...
  $protologue_links = [];
  if (array_setr('description', TRUE, $renderTemplate) ) {
    $external_links = cdm_ws_get(CDM_WS_NAME_PROTOLOGUE_LINKS, $taxon_name->uuid);
    if($external_links){
      foreach ($external_links as $link) {
        if (!empty($link->uri)) {
          // for the link see also cdm_external_uri()
          $protologue_links[] = l(font_awesome_icon_markup('fa-book'), $link->uri, ['html' => true]);
          }
        }
      }

    // ---------------

    $additional_pub_markup = '';
      $descriptions = cdm_ws_get(CDM_WS_PORTAL_NAME_DESCRIPTIONS, $taxon_name->uuid);
      if($descriptions) {
        foreach ($descriptions as $description) {
          if (!empty($description)) {
            $additional_citations = [];
            $additional_data = [];
            foreach ($description->elements as $description_element) {
              if (isset($description_element->multilanguageText_L10n) && $description_element->multilanguageText_L10n->text) {
                RenderHints::setAnnotationsAndSourceConfig(synonymy_annotations_and_source_config());
                $annotations_and_sources = handle_annotations_and_sources($description_element);
                // synonymy_annotations_and_source_config() has 'sources_as_content' => FALSE, so no need to handle inline sources here
                $element_media = cdm_description_element_media(
                  $description_element,
                  [
                    'application/pdf',
                    'image/png',
                    'image/jpeg',
                    'image/gif',
                    'text/html',
                  ]
                );
                if (isset($description_element->feature) && $description_element->feature->uuid == UUID_ADDITIONAL_PUBLICATION) {
                   $additional_citations[] = ' [& ' . trim($description_element->multilanguageText_L10n->text) . $element_media . $annotations_and_sources->footNoteKeysMarkup() .']';
                } else {
                  $additional_data[] = ' [' . trim($description_element->multilanguageText_L10n->text) . $element_media . $annotations_and_sources->footNoteKeysMarkup(). ']';
                }
              }
            }
            // merge
            $additional_citations = array_merge($additional_citations, $additional_data);
            $additional_pub_markup .= join(',', $additional_citations);
          }
        }
      }
      if($additional_pub_markup){
        $additional_pub_markup = ' ' . $additional_pub_markup . '. '; // surround with space etc.
      }
      array_setr('description', $additional_pub_markup . join(', ', $protologue_links), $renderTemplate);
      array_replace_keyr('description', 'protologue', $renderTemplate); // in preparation for #9319
  }

  // Render.
  $out = '';
  if(isset($_REQUEST['RENDER_PATH'])){
    // developer option to show the render path with each taxon name
    $out .= '<span class="render-path">' . RenderHints::getRenderPath() . '</span>';
  }
  $out .= '<span class="' . html_class_attribute_ref($taxon_name_or_taxon_base) . '" id="' . $taxon_name_or_taxon_base->uuid
   .'" data-cdm-ref="/name/' . $taxon_name->uuid . '">';
  foreach ($renderTemplate as $partName => $part) {
    $separator = '';
    $partHtml = '';
    $uri = FALSE;
    if (!is_array($part)) {
      continue;
    }
    if (isset($part['#uri']) && is_string($part['#uri'])) {
      $uri = $part['#uri'];
      unset($part['#uri']);
    }
    foreach ($part as $part => $content) {
      $html = '';
      if (is_array($content)) {
        $html = $content['#html'];
        if(isset($content['#separator'])) {
          $separator = $content['#separator'];
        }
      }
      elseif (is_string($content)) {
        $html = $content;
      }
      if($html){ // skip empty elements
        $partHtml .= '<span class="' . $part . '">' . $html . '</span>';
      }
    }
    if ($uri) {
      // cannot use l() here since the #uri already should have been processed through uri() at this point
      $out .= $separator . '<a href="' . $uri . '" class="' . $partName . '">' . $partHtml . '</a>';

    }
    else {
      $out .= $separator . $partHtml;
    }
  }
  $out .= '</span>';

  $annotations_and_sources = new AnnotationsAndSources();
  if(isset($foot_note_key_secRef)){
    // the nomenclatural status footnote key refers to the source citation
    $annotations_and_sources->addFootNoteKey($foot_note_key_secRef);
  }
  if($nom_status_fkey){
    // the nomenclatural status footnote key refers to the source citation
    $annotations_and_sources->addFootNoteKey($nom_status_fkey);
  }
  if(isset($nom_status_additional_source_fkey)){
    // the nomenclatural status footnote key refers to the source citation
    $annotations_and_sources->addFootNoteKey($nom_status_additional_source_fkey);
  }
  if ($show_taxon_name_annotations ) {
    if($taxon_base){
      $annotations_and_sources = handle_annotations_and_sources($taxon_base,
        null, null, $annotations_and_sources);
    }
    if (isset($taxon_name) && !isset($taxon_name-> nameLabel)) { //it is no dto
        $annotations_and_sources = handle_annotations_and_sources($taxon_name,
            null, null, $annotations_and_sources);
    }
  }
  $out .= $annotations_and_sources->footNoteKeysMarkup();
  return $out;
}

function render_taxon_list_entries($taxon_find_dto, $skip_render_template_parts, $taxonUri){

  $name = '<span class="' . "TaxonName" . '">' .  cdm_tagged_text_to_markup($taxon_find_dto->taxonTaggedText, $skip_render_template_parts)  . '</span>';
  $name  =  '<a href="' . $taxonUri . '" class="' . "NameAuthorPart" . '">' . $name . '</a>';
  return $name;
}

/**
 * Renders the markup for a CDM taxon dto instance.
 *
 * The layout of the name representation is configured by the
 * part_definitions and render_templates (see get_partDefinition() and
 * get_nameRenderTemplate())
 *
 * @param $taxon_name_or_taxon_base_dto
 *    A cdm TaxonBase or TaxonName DTO entity
 * @param $name_link
 *    URI to the taxon, the path provided by path_to_taxon() must be processed
 *    by url() before passing to this method
 * @param $reference_link
 *    URI to the reference, the path provided by path_to_reference() must be
 *    processed by url() before passing to this method
 * @param bool $show_taxon_name_annotations
 *    Enable the display of footnotes for annotations on the taxon and name
 *    (default: true)
 * @param bool $is_type_designation
 *    To indicate that the supplied taxon name is a name type designation.
 *    (default: false)
 * @param array $skip_render_template_parts
 *    The render template elements matching these part names will bes skipped.
 *    This parameter should only be used in rare cases like for suppressing
 *    the sec reference of synonyms. Normally the configuration of the
 *    name appearance should only be done via the render templates themselves. (default: [])
 * @param bool $is_invalid
 *   Indicates that this taxon is invalid. In this case the name part will be shown in double quotes.
 *   This is useful when rendering taxon relation ships. (default: false)
 *
 * @return string
 *  The markup for a taxon name.
 */
function render_new_taxon_or_name($taxon_name_or_taxon_base_dto, $isNotTitle = true, $name_link = NULL, $reference_link = NULL,
                              $show_taxon_name_annotations = true,  $show_taxon_annotations = true, $showRegistrations = true, $is_type_designation = false, $skip_render_template_parts = [], $is_invalid = false) {

  $taxon_status = NULL;
  $taxon_base = NULL;
  $nom_status_fkey = NULL; // FootNoteKey
  //if($taxon_name_or_taxon_base_dto->class == 'Taxon' || $taxon_name_or_taxon_base_dto->class == 'Synonym'){
  $taxon_base = $taxon_name_or_taxon_base_dto;
  if (is_array($taxon_name_or_taxon_base_dto)){
    $tagged_title = $taxon_name_or_taxon_base_dto;
  }else{
    if (isset($taxon_name_or_taxon_base_dto->taggedName)) {
      $tagged_name = $taxon_name_or_taxon_base_dto->taggedName;
    }
    else {
      if (isset_not_empty($taxon_name_or_taxon_base_dto->taxonTaggedText)) {
        $tagged_name = $taxon_name_or_taxon_base_dto->taxonTaggedText;
      }
      else {
        if (isset_not_empty($taxon_name_or_taxon_base_dto->entity) && $taxon_name_or_taxon_base_dto->entity->name->taggedName) {
          $tagged_name = $taxon_name_or_taxon_base_dto->entity->name->taggedName;
        }
        else if (isset_not_empty($taxon_name_or_taxon_base_dto->uuid)){
          $taxon_name = cdm_ws_get(CDM_WS_TAXON . '/$0/name', [$taxon_name_or_taxon_base_dto->uuid]);
        }
      }
    }
  }

  if (isset($taxon_name_or_taxon_base_dto->taxonStatusSymbol)) {
    $taxon_status = $taxon_name_or_taxon_base_dto->taxonStatusSymbol;
  }

  // use the TaxonBase.tagged_title so we have the secRef
  if (isset($taxon_name_or_taxon_base_dto->taggedLabel)) {
    $tagged_title = $taxon_name_or_taxon_base_dto->taggedLabel;
  }
  else {
    if (!isset_not_empty($tagged_title) && isset_not_empty($taxon_name_or_taxon_base_dto->entity) && $taxon_name_or_taxon_base_dto->entity->taggedTitle) {
      $tagged_title = $taxon_name_or_taxon_base_dto->entity->taggedTitle;
    }
  }


  $renderTemplate = get_nameRenderTemplate(RenderHints::getRenderPath(), $name_link, $reference_link);
  if (isset($taxon_base->entity) && isset_not_empty($taxon_base->entity->name)) {
    $partDefinition = get_partDefinition($taxon_base->entity->name->nameType);
  }
  else {
    if (isset($taxon_name_or_taxon_base_dto->nameType)) {
      $partDefinition = get_partDefinition($taxon_name_or_taxon_base_dto->nameType);
    }
  }


  // Apply definitions to template.
  if (isset_not_empty($partDefinition)) {
    foreach ($renderTemplate as $part => $uri) {

      if (isset($partDefinition[$part])) {
        $renderTemplate[$part] = $partDefinition[$part];
      }
      if (is_array($uri) && isset($uri['#uri'])) {
        $renderTemplate[$part]['#uri'] = $uri['#uri'];
      }
    }
  }



if (isset_not_empty($skip_render_template_parts)) {
        foreach ($skip_render_template_parts as $part) {
            unset($renderTemplate[$part]);
        }
    }
    if (isset_not_empty($tagged_title)){
      $secref_tagged_text = tagged_text_extract_reference_and_detail($tagged_title);
    }else{
      $secref_tagged_text = tagged_text_extract_reference_and_detail($tagged_name);
    }

    $secref_name_inSource_tagged_text = tagged_text_extract_secReference_name_in_source($tagged_title);
    // taxon names will have the nomenclatural reference in the tagged full title:
    $nomref_tagged_text = tagged_text_extract_reference($tagged_name);
    $nom_status_tagged_text = tagged_text_extract_nomstatus($tagged_name);
    $appended_phrase_tagged_text = array(); // this is filled later
    $doubtful_marker_markup = '';
    if ($isNotTitle && isset($tagged_name) ){

      if($tagged_title[0]->type == 'separator' ) {
        // get the taxonstatus symbol
        $doubtful_marker_markup = '<span class="taxon_status">' . $tagged_title[0]->text . '</span>';
      }
      $tagged_title = $tagged_name;

    }
    normalize_tagged_text($tagged_title);


    $is_valid_tagged_title =
        isset($tagged_title)
        && is_array($tagged_title)
        && isset($tagged_title[0]->text)
        && is_string($tagged_title[0]->text)
        && $tagged_title[0]->text != ''
        && isset($tagged_title[0]->type);
    $lastAuthorElementString = FALSE;

    $name_encasement = $is_invalid ? '"' : '';


    // split off all appendedPhrase item  from the end of the array (usually there only should  be one)
    if (isset_not_empty($tagged_title) && is_array($tagged_title)){
        while($tagged_title[count($tagged_title)-1]->type == "appendedPhrase"){
            $appended_phrase_tagged_text[] = array_pop($tagged_title);
        }
    }

    // Got to use second entry as first one, see ToDo comment below ...
    if ($is_valid_tagged_title) {

        $taggedName = $tagged_title;

        $hasNamePart_with_Authors = isset($renderTemplate['namePart']) && isset($renderTemplate['namePart']['authors']);
        $hasNameAuthorPart_with_Authors = isset($renderTemplate['nameAuthorPart']) && isset($renderTemplate['nameAuthorPart']['authors']);
        $hasStatusPart = isset($renderTemplate['statusPart']);

        if (!(($hasNamePart_with_Authors) || ($hasNameAuthorPart_with_Authors))) {
            // Find author and split off from name.
            // TODO expecting to find the author as the last element.
            /*
            if($taggedName[count($taggedName)- 1]->type == 'authors'){
              $authorTeam = $taggedName[count($taggedName)- 1]->text;
              unset($taggedName[count($taggedName)- 1]);
            }
            */

            // Remove all authors and everything behind.
            $taggedNameNew = array();
            $nameInSourceActive = false;
            foreach ($taggedName as $element) {
                if ($element->type != 'authors' && $element->type != 'nameInSourceSeparator' && !$nameInSourceActive && !($element->type == 'nomStatus' && !$hasStatusPart)) {
                    $taggedNameNew[] = $element;
                } else if ($element->type == 'nameInSourceSeparator' && !$nameInSourceActive) {
                    $nameInSourceActive = true;
                }else if ($element->type == 'nameInSourceSeparator' && $nameInSourceActive){
                    $nameInSourceActive = false;
                }else {
                    $lastAuthorElementString = $element->text;
                }
            }
            normalize_tagged_text($taggedNameNew);
            $revers_taggedName = array_reverse($taggedNameNew);
            $new_reverse_name = $revers_taggedName;
            foreach ($revers_taggedName as $element){
                //remove all separator from the end
                if (strpos($element->type, 'separator') !== false || strpos($element->type, 'Separator') !== false){
                    array_shift($new_reverse_name);
                }else{
                    break;
                }
            }
            $taggedNameNew = array_reverse($new_reverse_name);
            $taggedName = $taggedNameNew;

            unset($taggedNameNew);
        }

        $name = '<span class="' . "TaxonName" . '">' . $doubtful_marker_markup . $name_encasement . cdm_tagged_text_to_markup($taggedName) . $name_encasement . '</span>';
    }
    else if (isset($taxon_name_or_taxon_base_dto->label)){
        // use titleCache instead
        $name = '<span class="TaxonName_titleCache">' . $doubtful_marker_markup . $name_encasement . $taxon_name_or_taxon_base_dto->label  . $name_encasement . '</span>';
    }else{
      $name = '<span class="' . "TaxonName" . '">' . $doubtful_marker_markup . $name_encasement . cdm_tagged_text_to_markup($tagged_title) . $name_encasement . '</span>';
    }


    if(isset($appended_phrase_tagged_text[0])){
        $name .= ' <span class="appended-phrase">'. cdm_tagged_text_to_markup($appended_phrase_tagged_text) . '</span>';
    }

    // Fill name into $renderTemplate.
    array_setr('name', $name , $renderTemplate);

    // Fill with authorTeam.
    /*
    if($authorTeam){
      $authorTeamHtml = ' <span class="authorTeam">'.$authorTeam.'</span>';
      array_setr('authorTeam', $authorTeamHtml, $renderTemplate);
    }
    */

    // Fill with reference.
    if (isset($renderTemplate['referencePart']) && !$is_type_designation) {
        $registration_markup = "";
        if ($showRegistrations){
            $registrations = cdm_ws_get(CDM_WS_NAME, array($taxon_base->nameUuid, "registrations"));
            $registration_markup = render_registrations($registrations);
        }
       //

        // default separator
        $separator = '';

        // [Eckhard]:"Komma nach dem Taxonnamen ist grundsätzlich falsch,
        // Komma nach dem Autornamen ist überall dort falsch, wo ein "in" folgt."
       if (isset($renderTemplate['referencePart']['reference']) && (isset($nomref_tagged_text) || isset_not_empty($taxon_base->sourceString))) {

           if(isset_not_empty($taxon_base->sourceString)){
                // drupal message for debugging of #9599
                // drupal_set_message("reference/$0/nomenclaturalCitation' must no longer be used (type: "
                //  . $taxon_name_or_taxon_base->class . (isset($taxon_name_or_taxon_base->type) ? " - " +$taxon_name_or_taxon_base->type : ""  . ")"), "error");
                $citation = $taxon_base->sourceString;
                // Find preceding element of the reference.
                $precedingKey = get_preceding_contentElementKey('reference', $renderTemplate);
                if (str_beginsWith($citation, ", in")) {
                    $citation = substr($citation, 2);
                    $separator = ' ';
                }
                elseif (isset_not_empty($citation) && !str_beginsWith($citation, "in") && $precedingKey == 'authors') {
                    $separator = ', ';
                } else {
                    $separator = ' ';
                }
                $referenceArray['#separator'] = $separator;
                $referenceArray['#html'] = '<span class="reference">' . $citation . '</span>' . $registration_markup;

       } else {
                // this is the case for taxon names
               $options['html']= true;
               $nomref_sep = '';
               if (isset_not_empty($nomref_tagged_text) && is_tagged_text_sepatator_type($nomref_tagged_text[0]->type) ) {
                   $nomref_tagged_separator = array_shift($nomref_tagged_text);
                   $nomref_sep= $nomref_tagged_separator->text;
               }
               $referenceArray['#separator'] = $nomref_sep;
               $referenceArray['#html'] =  cdm_tagged_text_to_markup($nomref_tagged_text, $skiptags = array(), $tag = 'span', $options). $registration_markup;
       }

            array_setr('reference', $referenceArray, $renderTemplate);
       }

        // If authors have been removed from the name part the last named authorteam
        // should be added to the reference citation, otherwise, keep the separator
        // out of the reference.
        if (isset($renderTemplate['referencePart']['authors']) && $lastAuthorElementString) {
            // If the nomenclaturalReference citation is not included in the
            // reference part but display of the microreference
            // is wanted, append the microreference to the authorTeam.
            $citation = '';
            if (!isset($renderTemplate['referencePart']['reference']) && isset($renderTemplate['referencePart']['microreference'])) {
                $separator = ": ";
                $citation = $taxon_name->nomenclaturalMicroReference;
            }
            $referenceArray['#html'] = ' <span class="reference">' . $lastAuthorElementString . $separator . $citation . '</span>';
            array_setr('authors', $referenceArray, $renderTemplate);
        }
    }

    $is_reference_year = false;
    if (isset($renderTemplate['referenceYearPart']['reference.year'])) {
        if(isset($taxon_name->nomenclaturalSource->citation->datePublished)){
            $referenceArray['#html'] = ' <span class="reference">' . timePeriodToString($taxon_name->nomenclaturalSource->citation->datePublished) . '</span>';
            array_setr('reference.year', $referenceArray, $renderTemplate);
            $is_reference_year = true;
        }
    }

    // Fill with status.
    if(isset($renderTemplate['statusPart']['status'])){

        if (isset($nom_status_tagged_text[0])) {
            $tt_to_markup_options = array('html' => false);
            foreach ($nom_status_tagged_text as &$tt){
                if($tt->type == 'nomStatus'&& isset($tt->entityReference)) {
                    //$nom_status = cdm_ws_get(CDM_WS_NOMENCLATURALSTATUS, array($tt->entityReference->uuid));
                    $nom_status = $nom_status_tagged_text;

                    $tt_to_markup_options['html'] = true;
                }
            }
            if (isset_not_empty($taxon_base->nomenclaturalStatus) && isset_not_empty($taxon_base->nomenclaturalStatus->items)){
                foreach($taxon_base->nomenclaturalStatus->items as $nom_status){
                    $nom_status_code_fkey = handle_nomenclatural_status_as_footnote($nom_status);
                    $nom_status_fkey = handle_name_relationship_as_footnote($nom_status, false);
                }
            }

            //TEST
          $annotations_and_sources = new AnnotationsAndSources();

            if(isset($nom_status_fkey)){
              // the nomenclatural status footnote key refers to the source citation
              $annotations_and_sources->addFootNoteKey($nom_status_fkey);

            }
          if(isset($nom_status_code_fkey)){
            // the nomenclatural status code footnote key refers to the code citation
            $annotations_and_sources->addFootNoteKey($nom_status_code_fkey);

          }

          //TEST

            array_setr(
                'status',
                '<span class="nomenclatural_status">' . cdm_tagged_text_to_markup($nom_status_tagged_text, array('postSeparator'), 'span', $tt_to_markup_options) . $annotations_and_sources->footNoteKeysMarkup() . '</span>',
                $renderTemplate);
        }
    }
    if($isNotTitle){
        if (isset($taxon_name_or_taxon_base_dto->identifiers) && isset($taxon_name_or_taxon_base_dto->identifiers->items) && variable_get(CDM_SHOW_NAME_IDENTIFIER, 1) ) {
            $renderTemplate['identifierPart'] = array();
            $renderTemplate['identifierPart']['status'] = true;
            $renderTemplate['identifierPart']['identifier'] = '';
            $identifier = '';
            foreach ($taxon_name_or_taxon_base_dto->identifiers->items as $item){
                if (isset_not_empty($item->link)){
                    $identifier = '<a href="' . $item->link . '" class="' . $item->type . '"> ' . $item->identifier . '</a>';
                }else{
                    $identifier = '<span class="'. $item->type .'"> ' . $item->identifier . '</span>';
                }
            }
            $renderTemplate['identifierPart']['identifier'] = $identifier;
        }

    }

    if (isset($renderTemplate['secReferencePart'])){
        $annotations_and_sources = new AnnotationsAndSources();

        $secRef_markup = "";
        if(isset($secref_tagged_text[1])) {
            $post_separator_markup = $is_reference_year ? '.' : '';
            if (isset($nom_status_tagged_text[count($nom_status_tagged_text) - 1]) && ($nom_status_tagged_text[count($nom_status_tagged_text) - 1]->type == 'postSeparator')) {
                $post_separator_markup = cdm_tagged_text_to_markup(array($nom_status_tagged_text[count($nom_status_tagged_text) - 1]));
            }
            $footnote_markup = '';
            if (isset_not_empty($secref_name_inSource_tagged_text)){
                $secRef_markup = cdm_tagged_text_to_markup($secref_name_inSource_tagged_text);
            }
            $foot_note_key_secRef = "";
            if (isset($secref_tagged_text[1]->entityReference) && variable_get(CDM_SYNONYMY_ACCEPTED_TAXON_SEC_FOOTNOTE) == CDM_SEC_WITH_FOOTNOTE && $isNotTitle) {
              $footnote_markup .=  cdm_reference_markup($secref_tagged_text[1]) ;
//TODO: handle microReference
                //if (isset($secref_tagged_text[1]->entityReference) ){//&& isset($taxon_base->secSource->citationMicroReference)) {
                //    $footnote_markup .= (isset_not_empty($taxon_base->secSource->citationMicroReference) ? ': <span class="reference_detail">' . $taxon_base->secSource->citationMicroReference . '</span>' : '');
                //}
                if ($footnote_markup) {
                    $foot_note_key_secRef = FootnoteManager::addNewFootnote(RenderHints::getFootnoteListKey(), $footnote_markup);
                    if(isset($foot_note_key_secRef)){
                        // the nomenclatural status footnote key refers to the source citation
                        $annotations_and_sources->addFootNoteKey($foot_note_key_secRef);
                        $secRef_markup.= $annotations_and_sources->footNoteKeysMarkup();
                    }
                }
            }
            if (isset($secref_tagged_text[1]->entityReference) && variable_get(CDM_SYNONYMY_ACCEPTED_TAXON_SEC_FOOTNOTE) == CDM_SEC_INTERNAL_LINK && $isNotTitle) {

                $icon_link = cdm_internal_link(path_to_reference($secref_tagged_text[1]->entityReference->uuid));
                $secRef_markup = l($secRef_markup, path_to_reference($secref_tagged_text[1]->entityReference->uuid), array(
                    'attributes' => array(
                        "class" => "sec_reference",
                    ),
                    'absolute' => TRUE,
                    'html' => TRUE,
                ));
                $secRef_markup .= $icon_link . '</span>';


            }
            array_setr('secReference',
                $post_separator_markup
                . join('', cdm_tagged_text_values($secref_tagged_text))
                . $secRef_markup, $renderTemplate);
        }

    }

    // Fill with protologues etc...
    $protologue_links = [];
    if (array_setr('description', TRUE, $renderTemplate)) {
        $external_links = $taxon_name_or_taxon_base_dto->protologues;
        //$external_links = cdm_ws_get(CDM_WS_NAME_PROTOLOGUE_LINKS, $taxon_name->uuid);
        if(isset_not_empty($external_links)){
            foreach ($external_links as $link) {
                if (!empty($link->javaUri)) {
                    // for the link see also cdm_external_uri()
                    $protologue_links[] = l(font_awesome_icon_markup('fa-book'), $link->javaUri, ['html' => true]);
                }
            }
        }

        // ---------------

        $additional_pub_markup = '';
        $descriptions = $taxon_name_or_taxon_base_dto-> nameFacts;
       //$descriptions = cdm_ws_get(CDM_WS_PORTAL_NAME_DESCRIPTIONS, $taxon_name->uuid);
        if($descriptions) {
            foreach ($descriptions-> items as $description) {
                if (!empty($description)) {
                    $additional_citations = [];
                    $additional_data = [];
                    //if ($description->label == "Additional Publication") {
                        if (isset_not_empty($description->facts)){
                        foreach ($description->facts->items as $description_element) {
                            if (isset($description_element->typedLabel) ) {
                                RenderHints::setAnnotationsAndSourceConfig(synonymy_annotations_and_source_config());
                                $annotations_and_sources = handle_new_annotations_and_sources($description_element);
                                // synonymy_annotations_and_source_config() has 'sources_as_content' => FALSE, so no need to handle inline sources here
                               /* $element_media = cdm_new_description_element_media(
                                    $description_element,
                                    [
                                        'application/pdf',
                                        'image/png',
                                        'image/jpeg',
                                        'image/gif',
                                        'text/html',
                                    ]
                                );
                                */
                                if ($description->label == "Additional Publication") {
                                    $additional_citations[] = ' [& ' . trim($description_element->typedLabel[0]->label) . //$element_media .
                                        $annotations_and_sources->footNoteKeysMarkup() . ']';
                                } else {
                                    $additional_data[] = ' [' . trim($description_element->typedLabel[0]->label) . //$element_media .
                                        $annotations_and_sources->footNoteKeysMarkup() . ']';
                                }
                            }
                        }
                    }
                    // merge
                    $additional_citations = array_merge($additional_citations, $additional_data);
                    if (!empty($additional_pub_markup)){
                       $additional_pub_markup .= ", ";
                    }
                    $additional_pub_markup .= join(',', $additional_citations);
                }
            }
        }
        if($additional_pub_markup){
            $additional_pub_markup = ' ' . $additional_pub_markup . '. '; // surround with space etc.
        }
        array_setr('description', $additional_pub_markup . join(', ', $protologue_links), $renderTemplate);
        array_replace_keyr('description', 'protologue', $renderTemplate); // in preparation for #9319
    }

    // Render.
    $out = '';
    if(isset($_REQUEST['RENDER_PATH'])){
        // developer option to show the render path with each taxon name
        $out .= '<span class="render-path">' . RenderHints::getRenderPath() . '</span>';
    }
    $class_attribute =
    $out .= '<span class="' . html_class_attribute_ref($taxon_name_or_taxon_base_dto) . '" id="' . $taxon_name_or_taxon_base_dto->uuid
     //   . '" data-cdm-ref="/name/' . $taxon_name_or_taxon_base_dto->uuid . '" data-cdm-render-path="' . RenderHints::getRenderPath() .'">';
     . '" data-cdm-ref="/name/' . $taxon_name_or_taxon_base_dto->uuid . '">';
    foreach ($renderTemplate as $partName => $part) {
        $separator = '';
        $partHtml = '';
        $uri = FALSE;
        if (!is_array($part)) {
            continue;
        }
        if (isset($part['#uri']) && is_string($part['#uri'])) {
            $uri = $part['#uri'];
            unset($part['#uri']);
        }
        foreach ($part as $part => $content) {
            $html = '';
            if (is_array($content)) {
                $html = $content['#html'];
                if(isset($content['#separator'])) {
                    $separator = $content['#separator'];
                }
            }
            elseif (is_string($content)) {
                $html = $content;
            }
            if($html){ // skip empty elements
                $partHtml .= '<span class="' . $part . '">' . $html . '</span>';
            }
        }
        if ($uri) {
            // cannot use l() here since the #uri already should have been processed through uri() at this point
            $out .= $separator . '<a href="' . $uri . '" class="' . $partName . '">' . $partHtml . '</a>';

        }
        else {
            $out .= $separator . $partHtml;
        }
    }
    $out .= '</span>';

    $annotations_and_sources = new AnnotationsAndSources();
    //*TODO


    //if ($show_taxon_name_annotations) {
    //   $annotations_and_sources = handle_new_annotations_and_sources($taxon_name_or_taxon_base_dto->name,
    //        null, null, $annotations_and_sources);
    //}
    //handle annotations of taxonbase
    if ($show_taxon_annotations) {
        $annotations_and_sources = handle_new_annotations_and_sources($taxon_name_or_taxon_base_dto,
            null, null, $annotations_and_sources);

        $out .= $annotations_and_sources->footNoteKeysMarkup();
    }
    return $out;
}

function render_new_name_for_name_rels($taggedLabel, $taxon_name_uuid, $year = null, $name_type = null, $name_link = NULL, $reference_link = NULL,
                                  $show_taxon_name_annotations = true, $is_type_designation = false, $skip_render_template_parts = [], $is_invalid = false, $only_name_cache = false)
{

    $is_doubtful = false;

    $nom_status_fkey = null; // FootNoteKey


    //$is_doubtful = $taxon_name_or_taxon_base_dto->doubtful;




    $renderTemplate = get_nameRenderTemplate(RenderHints::getRenderPath(), $name_link, $reference_link);
    $currentTaxon = cache_get('current_taxon');
    if ($currentTaxon !== FALSE
      && isset($currentTaxon->data)
      && isset($currentTaxon->data->nameType)){
      $partDefinition = get_partDefinition($currentTaxon->data->nameType);
    }


    // Apply definitions to template.
    foreach ($renderTemplate as $part => $uri) {

        if (isset($partDefinition[$part])) {
            $renderTemplate[$part] = $partDefinition[$part];
        }
        if (is_array($uri) && isset($uri['#uri'])) {
            $renderTemplate[$part]['#uri'] = $uri['#uri'];
        }
    }

    foreach($skip_render_template_parts as $part){
        unset($renderTemplate[$part]);
    }


    $appended_phrase_tagged_text = array(); // this is filled later

    normalize_tagged_text($taggedLabel);

    $is_valid_tagged_title =
        isset($taggedLabel)
        && is_array($taggedLabel)
        && isset($taggedLabel[0]->text)
        && is_string($taggedLabel[0]->text)
        && $taggedLabel[0]->text != ''
        && isset($taggedLabel[0]->type);
    $lastAuthorElementString = FALSE;

    $name_encasement = $is_invalid ? '"' : '';
    $doubtful_marker = $is_doubtful ? '?&#8239;' : ''; // 	&#8239; =  NARROW NO-BREAK SPACE
    $doubtful_marker_markup = '';

    if($doubtful_marker){
        $doubtful_marker_markup = '<span class="doubtful">' . $doubtful_marker . '</span>';
        if($taggedLabel[0]->text == '?' ){
            // remove the first tagged text element
            unset($taggedLabel[0]);
        }
    }

    // split off all appendedPhrase item  from the end of the array (usually there only should  be one)


    // Got to use second entry as first one, see ToDo comment below ...
    if ($is_valid_tagged_title) {

        $taggedName = $taggedLabel;
        $hasNamePart_with_Authors = isset($renderTemplate['namePart']) && isset($renderTemplate['namePart']['authors']);
        $hasNameAuthorPart_with_Authors = isset($renderTemplate['nameAuthorPart']) && isset($renderTemplate['nameAuthorPart']['authors']);


        //if (!(($hasNamePart_with_Authors) || ($hasNameAuthorPart_with_Authors))) {
            // Find author and split off from name.
            // TODO expecting to find the author as the last element.
            /*
            if($taggedName[count($taggedName)- 1]->type == 'authors'){
              $authorTeam = $taggedName[count($taggedName)- 1]->text;
              unset($taggedName[count($taggedName)- 1]);
            }
            */

            // Remove all authors.
            $taggedNameNew = array();
            foreach ($taggedName as $element) {
                if ($element->type != 'authors') {
                    $taggedNameNew[] = $element;
                }
                else {
                    $lastAuthorElementString = $element->text;
                }
            }
            if ($only_name_cache){
                $taggedName = $taggedNameNew;
            }

            unset($taggedNameNew);
        }
        $name = '<span class="' . "TaxonName" . '">' . $doubtful_marker_markup . $name_encasement . cdm_tagged_text_to_markup($taggedName) . $name_encasement . '</span>';

    // Fill name into $renderTemplate.
    array_setr('name', $name , $renderTemplate);

    $is_reference_year = false;
    if (isset($renderTemplate['referenceYearPart']['reference.year']) && $year != null) {
        $referenceArray['#html'] = ' <span class="reference">' . $year. '</span>';
        array_setr('reference.year', $referenceArray, $renderTemplate);
        $is_reference_year = true;

    }

    $out = '';
    if(isset($_REQUEST['RENDER_PATH'])){
        // developer option to show the render path with each taxon name
        $out .= '<span class="render-path">' . RenderHints::getRenderPath() . '</span>';
    }
    $out .= '<span class="' . "TaxonName"
     //   . '" data-cdm-ref="/name/' . $taxon_name_uuid . '" data-cdm-render-path="' . RenderHints::getRenderPath() .'">';
     . '" data-cdm-ref="/name/' . $taxon_name_uuid . '">';
    foreach ($renderTemplate as $partName => $part) {
        $separator = '';
        $partHtml = '';
        $uri = FALSE;
        if (!is_array($part)) {
            continue;
        }
        if (isset($part['#uri']) && is_string($part['#uri'])) {
            $uri = $part['#uri'];
            unset($part['#uri']);
        }
        foreach ($part as $part => $content) {
            $html = '';
            if (is_array($content)) {
                $html = $content['#html'];
                if(isset($content['#separator'])) {
                    $separator = $content['#separator'];
                }
            }
            elseif (is_string($content)) {
                $html = $content;
            }
            if($html){ // skip empty elements
                $partHtml .= '<span class="' . $part . '">' . $html . '</span>';
            }
        }
        if ($uri) {
            // cannot use l() here since the #uri already should have been processed through uri() at this point
            $out .= $separator . '<a href="' . $uri . '" class="' . $partName . '">' . $partHtml . '</a>';

        }
        else {
            $out .= $separator . $partHtml;
        }
    }
    $out .= '</span>';



    return $out;
}

/**
 * Composes information for a registration from a dto object.
 *
 * Registrations which are not yet published are suppressed.
 *
 * @param $registration_dto
 * @param $with_citation
 *   Whether to show the citation.
 *
 * @return array
 *    A drupal render array with the elements:
 *    - 'name'
 *    - 'name-relations'
 *    - 'specimen_type_designations'
 *    - 'name_type_designations'
 *    - 'citation'
 *    - 'registration_date_and_institute'
 * @ingroup compose
 */
function compose_registration_dto_full($registration_dto, $with_citation = true)
{
  $render_array = array(
    '#prefix' => '<div class="registration">',
    '#suffix' => '</div>'
  );

  if(!(isset($registration_dto->identifier) && $registration_dto->status == 'PUBLISHED')){
    return $render_array;
  }

  $render_array['sub_headline'] = markup_to_render_array(join(", ", registration_types($registration_dto)),-10, '<h3 class="registration_type">' . t('Event: '), '</h3>' );
  $render_array['nomenclatural_act'] = array(
    '#weight' => 0,
    '#prefix' => '<div class="nomenclatural_act">',

    '#suffix' => '</div>'
  );

  $typified_name = null;

  // Nomenclatural act block element
  $last_footnote_listkey = RenderHints::setFootnoteListKey("nomenclatural_act");
  // name
  $name_relations = null;
  if(isset($registration_dto->nameRef) && $registration_dto->nameRef){
    $name = cdm_ws_get(CDM_WS_PORTAL_NAME, $registration_dto->nameRef->uuid);
    cdm_load_tagged_full_title($name);
    $render_array['nomenclatural_act']['published_name'] = markup_to_render_array('<div class="published-name">' . render_taxon_or_name($name, url(path_to_name($name->uuid)), NULL, true, false) . '</div>', 0);
    $name_relations = cdm_ws_fetch_all(str_replace("$0", $registration_dto->nameRef->uuid, CDM_WS_PORTAL_NAME_NAME_RELATIONS));
    // need to create the name relationships later, so that the foot notes are in correct order, see section // name relations
  } else {
    // in this case the registration must have a
    // typified name will be rendered later
    $typified_name = cdm_ws_get(CDM_WS_PORTAL_NAME, $registration_dto->typifiedNameRef->uuid);

  }

  // typedesignation in detail
  if(is_object($registration_dto->orderedTypeDesignationSets)) {
    $field_unit_uuids = array();
    $specimen_type_designation_refs = array();
    $name_type_designation_refs = array();
    foreach ((array)$registration_dto->orderedTypeDesignationSets as $workingset_ref => $obj) {
      $tokens = explode("#", $workingset_ref);
      $types_in_fieldunit = get_object_vars($obj); // convert into associative array

      if ($tokens[0] == 'NameTypeDesignation') {
        foreach ($types_in_fieldunit as $type_status => $entity_reference_list) {
          if(!isset($name_type_designation_refs[$type_status])){
            $name_type_designation_refs[$type_status]  = $entity_reference_list;
          } else {
            $specimen_type_designation_refs[$type_status] = array_merge($specimen_type_designation_refs[$type_status], $entity_reference_list);
          }
        }
      } else if ($tokens[0] == 'FieldUnit'){
        $field_unit_uuids[] = $tokens[1];
        foreach ($types_in_fieldunit as $type_status => $entity_reference_list) {
          if(!isset($specimen_type_designation_refs[$type_status])){
            $specimen_type_designation_refs[$type_status] =  $entity_reference_list;
          } else {
              foreach ($entity_reference_list as $entity_ref){
                  array_push($specimen_type_designation_refs[$type_status] ,$entity_ref);
              }
          }
        }
      } else {
        drupal_set_message("Unimplemented type: " . $tokens[0], 'error');
      }
    }
    // type designations which are in this nomenclatural act.
    if (count($name_type_designation_refs) > 0) {
      $render_array['nomenclatural_act']['name_type_designations'] = compose_name_type_designations($name_type_designation_refs);
      $render_array['nomenclatural_act']['name_type_designations']['#prefix'] = '<p class="name_type_designations">';
      $render_array['nomenclatural_act']['name_type_designations']['#suffix'] = '</p>';
      $render_array['nomenclatural_act']['name_type_designations']['#weight'] = 20;
    }
    if (count($field_unit_uuids) > 0) {
      $specimen_type_designations_array = compose_specimen_type_designations($specimen_type_designation_refs, true);
      $render_array['nomenclatural_act']['specimen_type_designations'] = $specimen_type_designations_array['type_designations'];
      $render_array['map'] = $specimen_type_designations_array['map'];
      $render_array['map']['#weight'] = $render_array['nomenclatural_act']['#weight'] + 20;
    }
  }

  // name relations
  if($name_relations){
    $render_array['nomenclatural_act']['name_relations'] = compose_name_relationships_list($name_relations, $registration_dto->nameRef->uuid, null);
    $render_array['nomenclatural_act']['name_relations']['#weight'] = 10;
  }

  // citation
  if ($with_citation) {
    $render_array['citation'] = markup_to_render_array(
      "<div class=\"citation nomenclatural_act_citation" . html_class_attribute_ref(new TypedEntityReference("Reference", $registration_dto->citationUuid)) . '" id="'.  $registration_dto->citationUuid . "\">"
      . "<span class=\"label\">published in: </span>"
      . $registration_dto->bibliographicInRefCitationString
      . l(custom_icon_font_markup('icon-interal-link-alt-solid', array('class' => array('superscript'))), path_to_reference($registration_dto->citationUuid), array('html' => true))
      . "</div>",
      $render_array['nomenclatural_act']['#weight'] + 10 );
  }

  $render_array['nomenclatural_act']['footnotes'] = markup_to_render_array(render_footnotes(),100);

  // END of nomenclatural act block
  RenderHints::setFootnoteListKey($last_footnote_listkey );

  if($typified_name){
    $render_array['typified_name'] = markup_to_render_array('<p class="typified-name">for ' . render_taxon_or_name($typified_name, url(path_to_name($typified_name->uuid))) . '</p>', 40);
  }

  // registration date and office
  $registration_date_insitute_markup = render_registration_date_and_institute($registration_dto);
  if($registration_date_insitute_markup){
    $render_array['registration_date_and_institute'] = markup_to_render_array(
      $registration_date_insitute_markup . '</p>',
      100);
  }

  $render_array['page_footnotes'] = markup_to_render_array(render_footnotes(), 110);

  return $render_array;
}


/**
 * Composes a compact representation for a registrationDTO object
 *
 * Registrations which are not yet published are suppressed.
 *
 * @param $registration_dto
 * @param $style string
 *   The style of how to compose the 'identifier' and 'registration_date_and_institute' part with the summary
 *   - 'citation': Similar to the appearance of nomenclatural acts in print media
 *   - 'list-item' : style suitable for result lists etc
 *
 * @return array
 *    A drupal render array with the elements:
 *    - 'registration-metadata' when $style == 'list-item'
 *    - 'summary'
 * @ingroup compose
 */
function compose_registration_dto_compact($registration_dto, $style = 'citation', $tag_enclosing_summary = 'p')
{
  $render_array = array();
  $media_link_map = array();

  if(!(isset($registration_dto->identifier) && $registration_dto->status == 'PUBLISHED')){
    return $render_array;
  }

  $registration_date_institute_markup = render_registration_date_and_institute($registration_dto, 'span');
  $identifier_markup = render_link_to_registration($registration_dto->identifier);

  $tagged_text_options = array();
  if(isset($registration_dto->nameRef)){
    $tagged_text_options[] = array(
      'filter-type' => 'name',
      'prefix' => '<span class="registered_name">',
      'suffix' => '</span>',
    );
  } else {
    $tagged_text_options[] = array(
      'filter-type' => 'name',
      'prefix' => '<span class="referenced_typified_name">',
      'suffix' => '</span>',
    );
  }
  cdm_tagged_text_add_options($registration_dto->summaryTaggedText, $tagged_text_options);
  $tagged_text_cropped = tagged_text_crop_at($registration_dto->summaryTaggedText, 'reference', '/[dD]esignated\s+[bB]y/');
  $tagged_text_expanded = cdm_tagged_text_expand_entity_references($tagged_text_cropped);
  foreach ($tagged_text_expanded  as $tagged_text){
    if(isset($tagged_text->entityReference->type) && $tagged_text->entityReference->type == 'SpecimenTypeDesignation') {
      $mediaDTOs = cdm_ws_get('typedesignation/$0/media', array($tagged_text->entityReference->uuid));
      if(isset($mediaDTOs[0]->uri)){
        $media_url_key = '{link-' . $mediaDTOs[0]->uuid . '}';
        $tagged_text->text = str_replace('[icon]', '[icon]' . $media_url_key, $tagged_text->text);
        $media_link_map[$media_url_key] =  cdm_external_uri($mediaDTOs[0]->uri, true);
      }
    }
  }
  $registation_markup = cdm_tagged_text_to_markup($tagged_text_expanded);
  foreach($media_link_map as $media_url_key => $link){
    $registation_markup = str_replace($media_url_key, $link, $registation_markup);
  }
  if($style == 'citation') {
    $registation_markup = $registation_markup . ' ' . $identifier_markup . ' ' . $registration_date_institute_markup;
  } else {
    $render_array['registration-metadata'] = markup_to_render_array('<div class="registration-metadata">' . $identifier_markup . ' ' . $registration_date_institute_markup. "</div>", -10);
  }
  $render_array['summary'] = markup_to_render_array('<' . $tag_enclosing_summary . ' class="registration-summary">' . $registation_markup . '</' . $tag_enclosing_summary . '>', 0);

  return $render_array;
}

/**
 * Renders the registrationDate and institutionTitleCache of the $registration_dto as markup.
 *
 * @param $registration_dto
 * @return string
 *    The markup or an empty string
 */
function render_registration_date_and_institute($registration_dto, $enclosing_tag = 'p') {
  $registration_date_institute_markup = '';
  if ($registration_dto->registrationDate) {
    $date_string = format_datetime($registration_dto->registrationDate);
    if (isset($registration_dto->institutionTitleCache) && $registration_dto->institutionTitleCache) {
      $registration_date_institute_markup =
        t("Registration on @date at @institution", array(
          '@date' => $date_string,
          '@institution' => $registration_dto->institutionTitleCache,
        ));
    } else {
      $registration_date_institute_markup =
        t("Registration on @date", array(
          '@date' => $date_string
        ));
    }
    $registration_date_institute_markup = '<' .$enclosing_tag . ' class="registration-date-and-institute">'. $registration_date_institute_markup . '</' .$enclosing_tag . '>';
  }
  return $registration_date_institute_markup;
}


/**
 * @param $registrations
 * @return string
 */
function render_registrations($registrations)
{
  $registration_markup = '';
  $registration_markup_array = array();
  if ($registrations) {
    foreach ($registrations as $reg) {
      $registration_markup_array[] = render_registration($reg);
    }
    $registration_markup = " Registration" . (count($registration_markup_array) > 1 ? 's: ' : ': ')
      . join(', ', $registration_markup_array);
  }
  return $registration_markup;
}


/**
 * Renders a registration
 *
 * TODO replace by compose_registration_dto_compact
 * @param $registration
 */
function render_registration($registration){
  $markup = '';

  if(isset($registration->identifier) && $registration->status == 'PUBLISHED'){
    $office_class_attribute = '';
    if(isset($registration->institution->titleCache)){
      $office_class_attribute = registration_institution_class_attribute($registration);
    }

    $markup = "<span class=\"registration $office_class_attribute\">" . render_link_to_registration($registration->identifier) . ', '
      .  format_datetime($registration->registrationDate, 'Y-m-d')
      . '</span>';
  }
  return $markup;
}

/**
 * @param $registration
 * @return string
 */
function registration_institution_class_attribute($registration_dto)
{
  if(isset($registration_dto->institutionTitleCache)){
    $institutionTitleCache = $registration_dto->institutionTitleCache;
  } else {
    // fall back option to also support cdm entities
    $institutionTitleCache = @$registration_dto->institution->titleCache;
  }
  return $institutionTitleCache ? 'registration-' . strtolower(preg_replace('/[^a-zA-Z0-9]/', '-', $institutionTitleCache)) : '';
}


/**
 * Renders and array of CDM TypeDesignations
 *
 *  - NameTypeDesignation
 *  - SpecimenTypeDesignation
 *  - TextualTypeDesignation
 *
 * @param array $type_designations an array of cdm TypeDesignation entities
 *  to render
 * @param string $enclosing_tag the tag element type to enclose the whole list
 *  of type designation with. By default this DOM element is <ul>
 * @param string $element_tag the tag element type to be used for each
 *  type designation item.
 * @param bool $link_to_specimen_page whether a specimen in type designation element
 *  should be a link or not.
 *
 * @return string The markup.
 *
 * @InGroup Render
 */
function render_type_designations($type_designations, $enclosing_tag = 'ul', $element_tag =  'li', $link_to_specimen_page = true) {

  // need to add element to render path since type designations
  // need other name render template
  RenderHints::pushToRenderStack('typedesignations');

  $out = '<' . $enclosing_tag .' class="typeDesignations">';
  $specimen_type_designations = array();
  $name_type_designations = array();
  $textual_type_designations = array();
  $separator = ',';

  foreach ($type_designations as $type_designation) {
    switch ($type_designation->class) {
      case 'SpecimenTypeDesignation':
        $specimen_type_designations[] = $type_designation;
        break;
      case 'NameTypeDesignation':
        $name_type_designations[] = $type_designation;
        break;
      case 'TextualTypeDesignation':
        $textual_type_designations[] = $type_designation;
        break;
      default:  throw new Exception('Unknown type designation class: ' . $type_designation->class);
    }
  }

  // NameTypeDesignation ..................................
  if(!empty($name_type_designations)){
    usort($name_type_designations, "compare_type_designations_by_status");
    foreach($name_type_designations as $name_type_designation){
      if ($name_type_designation->notDesignated) {
        $out .= '<'. $element_tag .' class="' . html_class_attribute_ref($name_type_designation) . '" id="' . $name_type_designation->uuid . '">' .  type_designation_status_label_markup($name_type_designation)  . ': '
          . t('not designated') . '</'. $element_tag .'>';
      }
      elseif (isset($name_type_designation->typeName)) {
        $link_to_name_page = url(path_to_name($name_type_designation->typeName->uuid));
        $out .= '<'. $element_tag .' class="' . html_class_attribute_ref($name_type_designation) . '" id="' . $name_type_designation->uuid . '">' .  type_designation_status_label_markup($name_type_designation) ;

        if (!empty($name_type_designation->designationSource->citation)) {
          $out .= type_designation_citation_layout($name_type_designation, $separator); // TODO type_designation_citation_layout() needs most probably to be replaced

        }
        $referenceUri = '';
        if (isset($name_type_designation->typeName->nomenclaturalSource->citation)) {
          $referenceUri = url(path_to_reference($name_type_designation->typeName->nomenclaturalSource->citation->uuid));
        }
        $out .= ': ' . render_taxon_or_name($name_type_designation->typeName, $link_to_name_page, $referenceUri, TRUE, true, TRUE);
      }
      RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
      $annotations_and_sources = handle_annotations_and_sources($name_type_designation);
      $out .= $annotations_and_sources->footNoteKeysMarkup();
    }
  } // END NameTypeDesignation

  // SpecimenTypeDesignation ...................................
  if (!empty($specimen_type_designations)) {
    usort($specimen_type_designations, "compare_specimen_type_designation");
    foreach ($specimen_type_designations as $specimen_type_designation) {
      $type_citation_markup = '';
      if ($specimen_type_designation->notDesignated) {
        $out .= '<' . $element_tag . ' class="' . html_class_attribute_ref($specimen_type_designation) . '" id="' . $specimen_type_designation->uuid . '">' . type_designation_status_label_markup($specimen_type_designation) . ': '
          . t('not designated') . '</' . $element_tag . '>';
      }
      else {

        if (!empty($specimen_type_designation->designationSource->citation)) {

          $citation_footnote_str = cdm_reference_markup($specimen_type_designation->designationSource->citation, NULL, FALSE, TRUE);
          $author_team = cdm_ws_get(CDM_WS_REFERENCE_AUTHORTEAM, $specimen_type_designation->designationSource->citation->uuid);

          if (!empty($author_team)) {
            $year = @timePeriodToString($specimen_type_designation->designationSource->citation->datePublished, TRUE, 'YYYY');

            if (isset_not_empty($author_team->teamMembers)){
              if (isset_not_empty($author_team->teamMembers[0]->familyName)){
                  $authorteam_str = $author_team->teamMembers[0]->familyName;
              }else{
                  $authorteam_str = $author_team->teamMembers[0]->titleCache;
              }
              if (count($author_team->teamMembers) > 1){
                $authorteam_str .= " & al.";
              }

            }else{
              if (isset_not_empty($author_team->familyName)){
                $authorteam_str = $author_team->familyName;
              }else{
                $authorteam_str = $author_team->titleCache;
              }

            }
            $authorteam_str = $authorteam_str . ($year ? ' ' : '') . $year;
            if ($authorteam_str == $specimen_type_designation->designationSource->citation->titleCache) {
              $citation_footnote_str = '';
            }
          }
          else {
            $authorteam_str = $citation_footnote_str;
            // no need for a footnote in case in case it is used as replacement for missing author teams
            $citation_footnote_str = '';
          }

          // for being registered a typedesignation MUST HAVE a citation, so we safely can handle the
          // Registration output under the checked condition that the citation is present
          $registration_markup = render_registrations($specimen_type_designation->registrations);
          $citation_footnote_str .= ($citation_footnote_str ? ' ' : '') . $registration_markup;

          $footnote_key_markup = '';
          if ($citation_footnote_str) {
            // footnotes should be rendered in the parent element so we
            // are relying on the FootnoteListKey set there
            $_fkey2 = FootnoteManager::addNewFootnote(RenderHints::getFootnoteListKey(), $citation_footnote_str);
            $footnote_key_markup = render_footnote_key($_fkey2, $separator, TRUE);
          }

          $type_citation_markup .= '&nbsp;(' . t('designated by') . '&nbsp;<span class="typeReference">' . $authorteam_str . '</span>';
          if (!empty($specimen_type_designation->designationSource->citationMicroReference)) {
            $type_citation_markup .= ': ' . trim($specimen_type_designation->designationSource->citationMicroReference);
          }
          $type_citation_markup .= $footnote_key_markup . ')';
        }

        $out .= '<' . $element_tag . ' class="' . html_class_attribute_ref($specimen_type_designation) . '" id="' . $specimen_type_designation->uuid . '">';
        $out .= type_designation_status_label_markup($specimen_type_designation) . $type_citation_markup;


        $derived_unit_dto = NULL;
        if (isset($specimen_type_designation->typeSpecimen)) {
          $derived_unit_dto = cdm_ws_get(CDM_WS_PORTAL_OCCURRENCE_AS_DTO, $specimen_type_designation->typeSpecimen->uuid);
        }

        if (!empty($derived_unit_dto->summaryLabel)) {
          $specimen_markup = $derived_unit_dto->summaryLabel;
          if ($link_to_specimen_page && isset($derived_unit_dto->mostSignificantIdentifier) && $derived_unit_dto->mostSignificantIdentifier) {
            $specimen_markup = str_replace($derived_unit_dto->mostSignificantIdentifier, l($derived_unit_dto->mostSignificantIdentifier, path_to_specimen($specimen_type_designation->typeSpecimen->uuid)), $specimen_markup);
          }
          $media_sources_markup = '';
          $annotations_and_sources = null;
          if (isset_not_empty($derived_unit_dto->listOfMedia)) {
            foreach ($derived_unit_dto->listOfMedia as $media_dto) {
              // adding the source citations
              if (isset_not_empty($media_dto->sources)) {
                foreach ($media_dto->sources as $source_dto) {
                  $source_dto->type = OriginalSourceType::PrimaryMediaSource;
                  RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
                  $annotations_and_sources = handle_annotations_and_sources($media_dto);
                }
              }
            }
          }
          if ($media_sources_markup) {
            $specimen_markup .=  $media_sources_markup ;
          }
          RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
          //$entity, $inline_text_prefix = null, $footnote_list_key_suggestion = null, AnnotationsAndSources $annotationsAndSources = null) {
          $annotations_and_sources = handle_annotations_and_sources($derived_unit_dto, null, null, $annotations_and_sources);
          $out .= ': <span class="' . html_class_attribute_ref($specimen_type_designation->typeSpecimen) . '" id="' . $specimen_type_designation->typeSpecimen->uuid . '">'
            . $specimen_markup
            . '</span>'; // . ': ' . theme('cdm_specimen', array('specimenTypeDesignation' => $derivedUnitFacadeInstance));
          if (!empty($derived_unit_dto->preferredStableUri)) {
            $out .= ' ' . l($derived_unit_dto->preferredStableUri, $derived_unit_dto->preferredStableUri, ['absolute' => TRUE]);
          }
          $out .= $annotations_and_sources->footNoteKeysMarkup();
        }

        $out .= '</' . $element_tag . '>';
      }
    }
  } // END Specimen type designations

  // TextualTypeDesignation .........................
  usort($textual_type_designations, 'compare_textual_type_designation');
  if(!empty($textual_type_designations)) {
      RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
      //RenderHints::setAnnotationsAndSourceConfig([
          // these settings differ from those provided by annotations_and_sources_config_typedesignations()
          // TODO is this by purpose? please document the reason for the difference
      //    'sources_as_content' => false, // as footnotes
       //  'link_to_name_used_in_source' => false,
      //    'link_to_reference' => true,
       //   'add_footnote_keys' => true,
       //   'bibliography_aware' => false
      //  ]
      //);
    foreach ($textual_type_designations as $textual_type_designation) {
      $annotations_and_sources = handle_annotations_and_sources($textual_type_designation);
      $encasement =  $textual_type_designation->verbatim ? '"' : '';
      $out .= '<' . $element_tag . ' class="' . html_class_attribute_ref($textual_type_designation) . '" id="' . $textual_type_designation->uuid . '">' . type_designation_status_label_markup(null)
        . ': ' .  $encasement . trim($textual_type_designation->text_L10n->text) . $encasement .  $annotations_and_sources->footNoteKeysMarkup() .'</' . $element_tag . '>';
//      if($annotations_and_sources->hasSourceReferences())){
//        $citation_markup = join(', ', getSourceReferences());
//      }
//      $out .= $citation_markup;
    }
  }

  // Footnotes for citations, collection acronyms.
  // footnotes should be rendered in the parent element so we
  // are relying on the FootnoteListKey set there
  $_fkey = FootnoteManager::addNewFootnote(
    RenderHints::getFootnoteListKey(),
    (isset($derived_unit_dto->collection->titleCache) ? $derived_unit_dto->collection->titleCache : FALSE)
  );
  $out .= render_footnote_key($_fkey, $separator);
  $out .= '</' . $enclosing_tag .'>';

  RenderHints::popFromRenderStack();

  return $out;
}

/**
 * @param $source_dto
 *
 * @return string
 */
function source_dto_markup($source_dto, $as_nom_ref = false, $as_footnote_markup = false) {
  $source_dto_markup = '';
  if ($as_nom_ref){
      if (isset_not_empty($source_dto->citation->abbrevTitleCache)) {
          $source_dto_markup .= $source_dto->citation->abbrevTitleCache;
      }
  }else if ($as_footnote_markup){
      if (isset_not_empty($source_dto->citation->titleCache)) {
          $source_dto_markup .= $source_dto->citation->titleCache;
      }
  }else{
    if (isset_not_empty($source_dto->citation->label)) {
      $source_dto_markup .= $source_dto->citation->label;
    }
  }

  if (isset_not_empty($source_dto->citationDetail)) {
    $source_dto_markup .= ': ' . $source_dto->citationDetail;
  }
  return $source_dto_markup;
}

/**
 * Creates markup for a list of SpecimenTypedesignationDTO
 *
 * @param array $specimen_typedesignation_dtos
 *  The SpecimenTypedesignationDTOs to be rendered
 *
 * @param bool $show_type_specimen
 *
 * @param string $enclosing_tag
 * @param string $element_tag
 *
 * @return string
 *   The markup.
 */
function render_specimen_typedesignation_dto($specimen_typedesignation_dtos, $show_type_specimen = FALSE, $enclosing_tag = 'ul', $element_tag = 'li'){

  // need to add element to render path since type designations
  // need other name render template
  RenderHints::pushToRenderStack('typedesignations');

  $out = '<' . $enclosing_tag .' class="typeDesignations">';
  $separator = ',';

  if (!empty($specimen_typedesignation_dtos)) {
    // usort($specimen_type_designations, "compare_specimen_type_designation"); // FIXME create compare function for SpecimenTypedesignationDTO
    foreach ($specimen_typedesignation_dtos as $std_dto) {
      $type_citation_markup = '';

      if (!empty($std_dto->designationSource->citation)) {
        // TODO this now can be simplified since SourceDTO has the label field, see #9896
        $citation_footnote_str = cdm_reference_markup($std_dto->designationSource->citation, null, false, true);
        $author_team = cdm_ws_get(CDM_WS_REFERENCE_AUTHORTEAM, $std_dto->designationSource->citation->uuid);

        if (!empty($author_team->titleCache)) {
          $year = @timePeriodToString($std_dto->designationSource->citation->datePublished, true, 'YYYY');
          $authorteam_str = $author_team->titleCache . ($year ? ' ' : '') . $year;
          if ($authorteam_str == $std_dto->designationSource->citation->label) {
            $citation_footnote_str = '';
          }
        } else {
          $authorteam_str = $citation_footnote_str;
          // no need for a footnote in case it is used as replacement for missing author teams
          $citation_footnote_str = '';
        }

        // for being registered a typedesignation MUST HAVE a citation, so it is save to handle the
        // Registration output in the conditional block which has been checked that the citation is present
        $registration_markup = render_registrations($std_dto->registrations);
        $citation_footnote_str .= ($citation_footnote_str ? ' ' : '') . $registration_markup;

        $footnote_key_markup = '';
        if ($citation_footnote_str) {
          // footnotes should be rendered in the parent element so we
          // are relying on the FootnoteListKey set there
          $_fkey2 = FootnoteManager::addNewFootnote(RenderHints::getFootnoteListKey(), $citation_footnote_str);
          $footnote_key_markup = render_footnote_key($_fkey2, $separator, TRUE);
        }

        $type_citation_markup .= '&nbsp;(' . t('designated by') . '&nbsp;<span class="typeReference">' . $authorteam_str . '</span>';
        if (!empty($std_dto->designationSource->citationMicroReference)) {
          $type_citation_markup .= ': ' . trim($std_dto->designationSource->citationMicroReference);
        }
        $type_citation_markup .= $footnote_key_markup . ')';
      }

      $out .= '<'. $element_tag .' class="' . html_class_attribute_ref($std_dto) . '" id="'. $std_dto -> uuid. '">';
      $names = "";
      if (isset_not_empty($std_dto->names)){
            foreach ($std_dto->names as $name){
                $names .= l($name->label, path_to_name($name->uuid))  ;
                $names .= "; ";
          }
      }
      $out .= type_designation_dto_status_label_markup($std_dto) . $type_citation_markup . " of ". $names;

      if($show_type_specimen){
        $derived_unit_dto = null;
        if (isset($std_dto->typeSpecimen)) {
          $derived_unit_dto = cdm_ws_get(CDM_WS_PORTAL_OCCURRENCE_AS_DTO, $std_dto->typeSpecimen->uuid);
        }

        if (!empty($derived_unit_dto->summaryLabel)) {
          $specimen_markup = $derived_unit_dto->summaryLabel;
          if(isset($derived_unit_dto->mostSignificantIdentifier) && $derived_unit_dto->mostSignificantIdentifier){
            $specimen_markup = str_replace($derived_unit_dto->mostSignificantIdentifier, l($derived_unit_dto->mostSignificantIdentifier, path_to_specimen($std_dto->typeSpecimen->uuid)), $specimen_markup);
          }
          RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());

          $annotations_and_sources = handle_annotations_and_sources($derived_unit_dto);
          $out .= ': <span class="' . html_class_attribute_ref($std_dto->typeSpecimen) . '" id="'. $std_dto->typeSpecimen -> uuid .'">'
            . $specimen_markup
            . '</span>'; // . ': ' . theme('cdm_specimen', array('specimenTypeDesignation' => $derivedUnitFacadeInstance));
          if(!empty($derived_unit_dto->preferredStableUri)){
            $out .= ' ' . l($derived_unit_dto->preferredStableUri, $derived_unit_dto->preferredStableUri, array('absolute' => true));
          }
          $out .= $annotations_and_sources->footNoteKeysMarkup();
        }
      }

      $out .= '</'. $element_tag .'>';
    }
    RenderHints::popFromRenderStack();
  }
  return $out;
}


/**
 * Composes the textual representation for the type designation of taxon name identified by the uuid in with a map for the location data.
 *
 * @param $taxon_name_uuid
 * @param $show_specimen_details
 * @return array
 *    A drupal render array with the following elements:
 *    - 'type_designations'
 *    - 'map'
 *    - 'specimens'
 *
 * @ingroup compose
 */
function compose_type_designations($taxon_name_uuid, $show_specimen_details = false)
{
  $render_array = array(
    'type_designations' => array(),
    'map' => array(),
    );
  $type_designations = cdm_ws_get(CDM_WS_PORTAL_NAME_TYPEDESIGNATIONS, $taxon_name_uuid);
  if ($type_designations) {
    usort($type_designations, 'compare_specimen_type_designation');
    $render_array['type_designations'] = markup_to_render_array(
      render_type_designations($type_designations, 'div', 'div')
    );

    $render_array['map'] = compose_type_designations_map($type_designations);
  }
  return $render_array;
}


/**
 * Composes the TypedEntityReference to name type designations passed as associatve array.
 *
 * @param $type_entity_refs_by_status array
 *   an associative array of name type type => TypedEntityReference for name type designations as
 *   produced by the eu.etaxonomy.cdm.api.service.name.TypeDesignationSetManager
 *
 * @ingroup compose
 */
function compose_name_type_designations($type_entity_refs_by_status){
  $render_array = array();
  $preferredStableUri = '';
  foreach($type_entity_refs_by_status as $type_status => $name_type_entityRefs){
    foreach ($name_type_entityRefs as $name_type_entity_ref){
        //this method does not exist and never existed???
     // $type_designation = cdm_ws_get(CDM_WS_TYPEDESIGNATION, array($name_type_entity_ref->uuid, 'preferredUri'));

      $footnote_keys = '';
//and name type designations aren't specimen, so we can remove this part of code
    //  if(isset($type_designation->typeSpecimen->preferredStableUri) && $type_designation->typeSpecimen->preferredStableUri){
     //   $preferredStableUri = $type_designation->typeSpecimen->preferredStableUri;
     // }
      // annotations and sources for the $derived_unit_facade_dto
      //RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
      RenderHints::setAnnotationsAndSourceConfig([
        // these settings differ from those provided by annotations_and_sources_config_typedesignations()
        // TODO is this by purpose? please document the reason for the difference
           'sources_as_content' => true, // as footnotes
           'link_to_name_used_in_source' => false,
           'link_to_reference' => true,
           'add_footnote_keys' => false,
           'bibliography_aware' => false
          ]
      );
      $annotations_and_sources = handle_annotations_and_sources($name_type_entity_ref);

      $render_array[] = markup_to_render_array('<div class="name_type_designation ' . html_class_attribute_ref($name_type_entity_ref)  . '" id="' .$name_type_entity_ref->uuid .
        '"><span class="type-status">'. ucfirst($type_status) . "</span>: "
       // . cdm_tagged_text_to_markup($name_type_entity_ref->taggedText)
          . render_new_name_for_name_rels($name_type_entity_ref->taggedText, $name_type_entity_ref->typeUuid, null, null,
              url(path_to_name( $name_type_entity_ref->typeUuid, null, null, false)))
       // . ($preferredStableUri ? " ". l($preferredStableUri,  $preferredStableUri) : '')
        . $annotations_and_sources->footNoteKeysMarkup()
        . '</div>');
      }
  }
  return $render_array;
}

/**
 * Composes the specimen type designations with map from the the $type_entity_refs
 *
 * @param $type_entity_refs array
 *   an associative array of specimen type type => TypedEntityReference for specimen type designations as
 *   produced by the eu.etaxonomy.cdm.api.service.name.TypeDesignationSetManager
 *
 * @param $show_media_specimen
 * @return array
 *    A drupal render array with the following elements:
 *    - 'type_designations'
 *    - 'map'
 *
 * @ingroup compose
 *
 */
function compose_specimen_type_designations($type_entity_refs, $show_media_specimen){

  $render_array = array();

  $type_designation_list = array();
  uksort($type_entity_refs, "compare_type_designation_status_labels");
  foreach($type_entity_refs as $type_status => $type_designation_entity_refs){
    foreach($type_designation_entity_refs as $type_designation_entity_ref){

      $type_designation = cdm_ws_get(CDM_WS_PORTAL_TYPEDESIGNATION, array($type_designation_entity_ref->uuid));
      $type_designation_list[] = $type_designation; // collect for the map

      $derived_unit_facade_dto = cdm_ws_get(CDM_WS_PORTAL_DERIVEDUNIT_FACADE, $type_designation->typeSpecimen->uuid);
      // the media specimen is not contained in the $type_designation returned by CDM_PORTAL_TYPEDESIGNATION, so we need to fetch it separately
      $mediaSpecimen = cdm_ws_get(CDM_WS_PORTAL_OCCURRENCE, array($type_designation->typeSpecimen->uuid, 'mediaSpecimen'));


      $preferredStableUri = '';
      $citation_markup = '';
      $media = '';

      // annotations and sources for the $derived_unit_facade_dto
      //RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
        RenderHints::setAnnotationsAndSourceConfig([
                // these settings differ from those provided by annotations_and_sources_config_typedesignations()
                // TODO is this by purpose? please document the reason for the difference
                'sources_as_content' => true, // as footnotes
                'link_to_name_used_in_source' => false,
                'link_to_reference' => true,
                'add_footnote_keys' => false,
                'bibliography_aware' => false
            ]
        );
      $annotations_and_sources = handle_annotations_and_sources($derived_unit_facade_dto);
      $source_citations = $annotations_and_sources->getSourceReferences();
      $foot_note_keys = $annotations_and_sources->footNoteKeysMarkup();

      // preferredStableUri
      if(isset($type_designation->typeSpecimen->preferredStableUri) && $type_designation->typeSpecimen->preferredStableUri){
        $preferredStableUri = $type_designation->typeSpecimen->preferredStableUri;
      }

      if($show_media_specimen && $mediaSpecimen){
        // compose output
        // mediaURI
        if(isset($mediaSpecimen->representations[0])) {
          $gallery_settings = getGallerySettings(CDM_DATAPORTAL_SPECIMEN_GALLERY_NAME);
          $captionElements = array(
            '#uri' => t('open media'),
            'elements' => array('-none-'),
            'sources_as_content' => true
          );
          $media = compose_cdm_media_gallery(array(
            'mediaList' => array($mediaSpecimen),
            'galleryName' => CDM_DATAPORTAL_TYPE_SPECIMEN_GALLERY_NAME . '_' . $type_designation_entity_ref->uuid,
            'maxExtend' => $gallery_settings['cdm_dataportal_media_maxextend'],
            'cols' => $gallery_settings['cdm_dataportal_media_cols'],
            'captionElements' => $captionElements,
          ));
        }
        // citation and detail for the media specimen
        //RenderHints::setAnnotationsAndSourceConfig(annotations_and_sources_config_typedesignations());
          RenderHints::setAnnotationsAndSourceConfig([
                  // these settings differ from those provided by annotations_and_sources_config_typedesignations()
                  // TODO is this by purpose? please document the reason for the difference
                  'sources_as_content' => true, // as footnotes
                  'link_to_name_used_in_source' => false,
                  'link_to_reference' => true,
                  'add_footnote_keys' => false,
                  'bibliography_aware' => false
              ]
          );
        $annotations_and_sources = handle_annotations_and_sources($mediaSpecimen);
        if($annotations_and_sources->hasSourceReferences()){
          $source_citations = array_merge($source_citations, $annotations_and_sources->getSourceReferences());
        }
        if($annotations_and_sources->hasFootnoteKeys()){
          $foot_note_keys .= ', ' . $annotations_and_sources->footNoteKeysMarkup();
        }
      }

      $citation_markup = join(', ', $source_citations);

      $specimen_markup = $derived_unit_facade_dto->titleCache;
      if(isset($derived_unit_facade_dto->specimenLabel) && $derived_unit_facade_dto->specimenLabel){
        $specimen_markup = str_replace(
          $derived_unit_facade_dto->specimenLabel,
          l($derived_unit_facade_dto->specimenLabel, path_to_specimen($type_designation->typeSpecimen->uuid)), $specimen_markup);
      }

      $type_designation_render_array = markup_to_render_array(
        '<div class="type_designation_entity_ref ' . html_class_attribute_ref($type_designation_entity_ref)  . '" id="' . $type_designation_entity_ref->uuid .'">
          <span class="type-status">' . ucfirst($type_status) . "</span>: "
        . $specimen_markup . $foot_note_keys
        . ($citation_markup ? ' '. $citation_markup : '')
        . ($preferredStableUri ? " ". l($preferredStableUri,  $preferredStableUri) : '')
        . $media
        . '</div>');

      $render_array['type_designations'][] = $type_designation_render_array;
    }
  }
  if(count($type_designation_list) > 0 ){
    $render_array['map'] = compose_type_designations_map($type_designation_list);
  } else {
    $render_array['map'] = array();
  }
  return $render_array;
}

/**
 * Creates the markup for the given name relationship.
 *
 * For the footnotes see handle_annotations_and_sources().
 *
 * @param $other_name
 *      The other name from the NameRelationship see get_other_name()
 * @param $current_taxon_uuid
 * @param $show_name_cache_only
 *    The nameCache will be shown instead of the titleCache if this parameter is true.
 * @return null|string
 *    The markup or null
 *
 * @see \get_other_name
 */
function name_relationship_markup($current_name_uuid, $name_rel, $current_taxon_uuid, $show_name_cache_only = false){

  $relationship_markup = null;

  $other_name = get_other_name($current_name_uuid, $name_rel);

  cdm_load_tagged_full_title($other_name);

  $highlighted_synonym_uuid = isset ($other_name->taxonBases[0]->uuid) ? $other_name->taxonBases[0]->uuid : '';
  if($show_name_cache_only){
    $relationship_markup = l(
      '<span class="' . html_class_attribute_ref($other_name) . '" id="' . $other_name->uuid. '">' . $other_name->nameCache . '</span>',
      path_to_name($other_name->uuid, $current_taxon_uuid, $highlighted_synonym_uuid, false),
      array('html' => true)
    );
    $annotations_and_sources = handle_annotations_and_sources($other_name);
    $relationship_markup .= $annotations_and_sources->footNoteKeysMarkup();
  } else {
    $relationship_markup = render_taxon_or_name($other_name,
      url(path_to_name($other_name->uuid, $current_taxon_uuid, $highlighted_synonym_uuid, false))
    );
  }

  return $relationship_markup;
}

/**
 * Creates the markup for the given name relationship.
 *
 * For the footnotes see handle_annotations_and_sources().
 *
 * @param $name_rel
 *      The NamerelationDTO
 * @param $current_taxon_uuid
 * @param $show_name_cache_only
 *    The nameCache will be shown instead of the titleCache if this parameter is true.
 * @return null|string
 *    The markup or null
 *
 * @see \get_other_name
 */
function name_relationship_new_markup($name_rel, $current_taxon_uuid, $name_type, $show_name_cache_only = false){

    $relationship_markup = null;
    //taggedText
    $other_name = $name_rel->nameLabel;

    //cdm_load_tagged_full_title($other_name);

    $highlighted_synonym_uuid = isset ($name_rel->nameUuid) ? $name_rel->nameUuid : '';
   /* if($show_name_cache_only){
        $skip_tags = array();
        $skip_tags[] = 'authors';
        $relationship_markup = l(
            '<span class="' . html_class_attribute_ref($other_name) . '"">' . cdm_tagged_text_to_markup($other_name, ) . '</span>',
            path_to_name($name_rel->nameUuid, $current_taxon_uuid, $highlighted_synonym_uuid, false),
            array('html' => true)
        );
        //$annotations_and_sources = handle_annotations_and_sources($other_name);
        //$relationship_markup .= $annotations_and_sources->footNoteKeysMarkup();
    } else {*/
        $relationship_markup = render_new_name_for_name_rels($other_name, $name_rel-> nameUuid, $name_rel->year, $name_type,
            url(path_to_name($name_rel->nameUuid, $current_taxon_uuid, $highlighted_synonym_uuid, false)), NULL,
                true, false, [], false, $show_name_cache_only);
    //}

    return $relationship_markup;
}





/**
 * Determined the other name which is contained in the NameRelationship entity.
 *
 * @param $current_name_uuid
 *   The uuid of this name.
 * @param $name_rel
 *   The cdm NameRelationship entity
 *
 * @return object
 *   The other cdm Name entity.
 */
function get_other_name($current_name_uuid, $name_rel) {
  $current_name_is_toName = $current_name_uuid == $name_rel->toName->uuid;

  if ($current_name_is_toName) {
    $name = $name_rel->fromName;
  }
  else {
    $name = $name_rel->toName;
  }
  return $name;
}


/**
 * Composes an inline representation of selected name relationships
 *
 * The output of this function will be usually appended to taxon name representations.
 * Only the following types are displayed: LATER_HOMONYM, TREATED_AS_LATER_HOMONYM, BLOCKING_NAME_FOR, ORTHOGRAPHIC_VARIANT
 *
 * LATER_HOMONYM, TREATED_AS_LATER_HOMONYM, BLOCKING_NAME_FOR are displayed as
 * non {titleCache} nec {titleCache} nec {titleCache} whereas the related names
 * are ordered alphabetically.
 *
 * ORTHOGRAPHIC_VARIANT is displayed as 'ort. var. {nameCache}'
 *
 * Related issues:
 *   - https://dev.e-taxonomy.eu/redmine/issues/5697 "Show name conserved against as [non xxx]"
 *   - https://dev.e-taxonomy.eu/redmine/issues/6678 "How to correctly show name relationship "orth. var." in dataportal"
 *   - https://dev.e-taxonomy.eu/redmine/issues/5857
 *   - https://dev.e-taxonomy.eu/redmine/issues/2001 "[Cichorieae Portal] Name Relationship -> blocking name are not shown"
 *
 * @param $name_relations
 *    The list of CDM NameRelationsips
 * @param $current_name_uuid
 *    The Uuid of the name for which the relations are to be rendered, the current name will be hidden when
 *    rendering the relation an only the other name is shown. Parameter is REQUIRED.
 * @param $suppress_if_current_name_is_source
 *    The display of the relation will be
 *    suppressed is the current name is on the source of the relation edge.
 *    That is if it is on the from side of the relation. Except for 'blocking name for' which is
 *    an inverse relation. For this relation type the toName is taken in to account.
 * @param $current_taxon_uuid
 *    The taxon to be omitted from related taxa. This is only used to create links, see path_to_name()
 * @return array
 *    A drupal render array
 *
 * @ingroup Compose
 */
function compose_name_relationships_inline($name_relations, $current_name_uuid, $current_taxon_uuid, $suppress_if_current_name_is_source = true) {

  RenderHints::pushToRenderStack('homonym');
  // the render stack element homonyms is being used in the default render templates !!!, see NameRenderConfiguration::CDM_NAME_RENDER_TEMPLATES_DEFAULT

  $selected_name_rel_uuids = variable_get(CDM_NAME_RELATIONSHIP_INLINE_TYPES, unserialize(CDM_NAME_RELATIONSHIP_INLINE_TYPES_DEFAULT));
  $name_rel_type_filter = array('direct' => array(), 'inverse' => array());
  foreach ($selected_name_rel_uuids as $uuid){
    $name_rel_type_filter['direct'][$uuid] = $uuid;
    if($uuid != UUID_NAMERELATIONSHIPTYPE_MISSPELLING){
      $name_rel_type_filter['inverse'][$uuid] = $uuid;
    }
  }

  $list_prefix = '<span class="name_relationships">[';
  $list_suffix = ']</span>';
  $item_prefix = '<span class="item">';
  $item_suffix = '</span> ';
  $render_array = compose_name_relationships($name_relations, $name_rel_type_filter, $current_name_uuid, $current_taxon_uuid, $list_prefix, $list_suffix, $item_prefix, $item_suffix);

  // remove the glue space from the last item element which has been added by the $item_suffix = '</span> '
  $items_ctn = count($render_array['list']['items']);
  if($items_ctn){
    $render_array['list']['items'][$items_ctn - 1]['#suffix'] = '</span>';
  }

  RenderHints::popFromRenderStack();
  return $render_array;
}

/**
 * Composes an inline representation of selected name relationships
 *
 * The output of this function will be usually appended to taxon name representations.
 * Only the following types are displayed: LATER_HOMONYM, TREATED_AS_LATER_HOMONYM, BLOCKING_NAME_FOR, ORTHOGRAPHIC_VARIANT
 *
 * LATER_HOMONYM, TREATED_AS_LATER_HOMONYM, BLOCKING_NAME_FOR are displayed as
 * non {titleCache} nec {titleCache} nec {titleCache} whereas the related names
 * are ordered alphabetically.
 *
 * ORTHOGRAPHIC_VARIANT is displayed as 'ort. var. {nameCache}'
 *
 * Related issues:
 *   - https://dev.e-taxonomy.eu/redmine/issues/5697 "Show name conserved against as [non xxx]"
 *   - https://dev.e-taxonomy.eu/redmine/issues/6678 "How to correctly show name relationship "orth. var." in dataportal"
 *   - https://dev.e-taxonomy.eu/redmine/issues/5857
 *   - https://dev.e-taxonomy.eu/redmine/issues/2001 "[Cichorieae Portal] Name Relationship -> blocking name are not shown"
 *
 * @param $name_relations
 *    The list of CDM NameRelationsips
 * @param $current_name_uuid
 *    The Uuid of the name for which the relations are to be rendered, the current name will be hidden when
 *    rendering the relation an only the other name is shown. Parameter is REQUIRED.
 * @param $suppress_if_current_name_is_source
 *    The display of the relation will be
 *    suppressed is the current name is on the source of the relation edge.
 *    That is if it is on the from side of the relation. Except for 'blocking name for' which is
 *    an inverse relation. For this relation type the toName is taken in to account.
 * @param $current_taxon_uuid
 *    The taxon to be omitted from related taxa. This is only used to create links, see path_to_name()
 * @return array
 *    A drupal render array
 *
 * @ingroup Compose
 */
function compose_new_name_relationships_inline($name_relations, $current_taxon_uuid, $name_type, $suppress_if_current_name_is_source = true) {

    RenderHints::pushToRenderStack('homonym');
    // the render stack element homonyms is being used in the default render templates !!!, see NameRenderConfiguration::CDM_NAME_RENDER_TEMPLATES_DEFAULT

    $selected_name_rel_uuids = variable_get(CDM_NAME_RELATIONSHIP_INLINE_TYPES, unserialize(CDM_NAME_RELATIONSHIP_INLINE_TYPES_DEFAULT));
    $name_rel_type_filter = array('direct' => array(), 'inverse' => array());
    foreach ($selected_name_rel_uuids as $uuid){
        $name_rel_type_filter['direct'][$uuid] = $uuid;
        if($uuid != UUID_NAMERELATIONSHIPTYPE_MISSPELLING && ($uuid != UUID_NAMERELATIONSHIPTYPE_LATER_ISONYM || variable_get(CDM_SHOW_INVERSE_ISONYM, false)) && ($uuid != UUID_NAMERELATIONSHIPTYPE_LATER_HOMONYM || variable_get(CDM_SHOW_INVERSE_HOMONYM, true))){
            $name_rel_type_filter['inverse'][$uuid] = $uuid;
        }
    }

    $list_prefix = '<span class="name_relationships">[';
    $list_suffix = ']</span>';
    $item_prefix = '<span class="item">';
    $item_suffix = '</span> ';
    $render_array = compose_new_name_relationships($name_relations, $name_rel_type_filter,  $current_taxon_uuid, $name_type, $list_prefix, $list_suffix, $item_prefix, $item_suffix);

    // remove the glue space from the last item element which has been added by the $item_suffix = '</span> '
    $items_ctn = count($render_array['list']['items']);
    if($items_ctn){
        $render_array['list']['items'][$items_ctn - 1]['#suffix'] = '</span>';
    }

    RenderHints::popFromRenderStack();
    return $render_array;
}


/**
 * Composes a list representation of the name relationships.
 *
 * The output of this function will be usually appended to taxon name representations.
 *
 * Related issues:
 *   - https://dev.e-taxonomy.eu/redmine/issues/5697 "Show name conserved against as [non xxx]"
 *   - https://dev.e-taxonomy.eu/redmine/issues/6678 "How to correctly show name relationship "orth. var." in dataportal"
 *   - https://dev.e-taxonomy.eu/redmine/issues/5857
 *
 * @param $name_relations
 *    The list of CDM NameRelationsips
 * @param $current_name_uuid
 *    The Uuid of the name for which the relations are to be rendered, the current name will be hidden when
 *    rendering the relation an only the other name is shown. Parameter is REQUIRED.
 * @param $current_taxon_uuid
 *    The taxon to be omitted from related taxa. This is only used to create links, see path_to_name()
 * @return array
 *    A drupal render array
 *
 * @ingroup Compose
 */
function compose_name_relationships_list($name_relations, $current_name_uuid, $current_taxon_uuid) {

  // $ordered_name_relation_type_uuids = array_keys(cdm_terms_by_type_as_option('NameRelationshipType', CDM_ORDER_BY_ORDER_INDEX_ASC));

  $key = 'name_relationships';
  RenderHints::pushToRenderStack($key);
  if(RenderHints::isUnsetFootnoteListKey()){
    RenderHints::setFootnoteListKey($key);
  }
  // the render stack element homonyms is being used in the default render templates !!!, see CDM_NAME_RENDER_TEMPLATES_DEFAULT

  $selected_name_rel_uuids = variable_get(CDM_NAME_RELATIONSHIP_LIST_TYPES, cdm_vocabulary_as_defaults(UUID_NAME_RELATIONSHIP_TYPE));
  $name_rel_type_filter = array('direct' => array(), 'inverse' => array());
  foreach ($selected_name_rel_uuids as $uuid){
    $name_rel_type_filter['direct'][$uuid] = $uuid;
    $name_rel_type_filter['inverse'][$uuid] = $uuid;
  }

  $list_prefix = '<div class="relationships_list name_relationships">';
  $list_suffix = '</div>';
  $item_prefix = '<div class="item">';
  $item_suffix = '</div>';

  $render_array = compose_name_relationships($name_relations, $name_rel_type_filter, $current_name_uuid, $current_taxon_uuid, $list_prefix, $list_suffix, $item_prefix, $item_suffix);

  RenderHints::popFromRenderStack();
  if(RenderHints::getFootnoteListKey() == $key) {
    $render_array['footnotes'] = markup_to_render_array(render_footnotes(RenderHints::getFootnoteListKey()));
    RenderHints::clearFootnoteListKey();
  }
  return $render_array;
}

/**
 * @param $name_relations
 * @param $name_rel_type_filter
 *   Associative array with two keys:
 *   - 'direct': the relationship type uuids for the direct direction of the relation edge to be included
 *   - 'inverse': the relationship type uuids for the direct direction of the relation edge to be included
 * @param $current_name_uuid
 * @param $current_taxon_uuid
 * @param $list_prefix
 * @param $list_suffix
 * @param $item_prefix
 * @param $item_suffix
 * @return array
 *
 * @ingroup Compose
 */
function compose_name_relationships($name_relations, $name_rel_type_filter, $current_name_uuid, $current_taxon_uuid,
                                    $list_prefix, $list_suffix, $item_prefix, $item_suffix)
{
  $non_nec_name_reltype_uuids = array(UUID_NAMERELATIONSHIPTYPE_LATER_HOMONYM,
    UUID_NAMERELATIONSHIPTYPE_TREATED_AS_LATER_HOMONYM,
    UUID_NAMERELATIONSHIPTYPE_CONSERVED_AGAINST,
    UUID_NAMERELATIONSHIPTYPE_MISSPELLING,
    UUID_NAMERELATIONSHIPTYPE_BLOCKING_NAME_FOR,
    UUID_NAMERELATIONSHIPTYPE_AVOIDS_HOMONYM_OF,
    UUID_NAMERELATIONSHIPTYPE_IS_NOT);

  $render_array = array(
    'list' => array(
      '#prefix' => $list_prefix,
      '#suffix' => $list_suffix,
      'items' => array()
    ),
    'footnotes' => array()
  );

  if ($name_relations) {

    // remove all relations which are not selected in the settings and
    // separate all LATER_HOMONYM, TREATED_AS_LATER_HOMONYM, BLOCKING_NAME_FOR relations and ORTHOGRAPHIC_VARIANTs
    // for special handling
    $filtered_name_rels = array();
    $non_nec_name_rels = array();
    $orthographic_variants = array();
    foreach ($name_relations as $name_rel) {
      $rel_type_uuid = isset($name_rel->type->uuid)?$name_rel->type->uuid:null;
      $is_inverse_relation = $current_name_uuid == $name_rel->toName->uuid;
      if ((!$is_inverse_relation && isset($name_rel_type_filter['direct'][$rel_type_uuid]) && $name_rel_type_filter['direct'][$rel_type_uuid])
        ||($is_inverse_relation && isset($name_rel_type_filter['inverse'][$rel_type_uuid]) && $name_rel_type_filter['inverse'][$rel_type_uuid])) {

        if (array_search($rel_type_uuid, $non_nec_name_reltype_uuids) !== false && (
            $current_name_uuid == $name_rel->fromName->uuid && $rel_type_uuid != UUID_NAMERELATIONSHIPTYPE_BLOCKING_NAME_FOR
            || $current_name_uuid == $name_rel->toName->uuid && $rel_type_uuid == UUID_NAMERELATIONSHIPTYPE_BLOCKING_NAME_FOR
          )
        ){
          $non_nec_name_rels[] = $name_rel;
        } else if (UUID_NAMERELATIONSHIPTYPE_ORTHOGRAPHIC_VARIANT == $rel_type_uuid) {
          $orthographic_variants[] = $name_rel;
        } else {

          $filtered_name_rels[] = $name_rel;
        }
      }
    }
    $name_relations = $filtered_name_rels;

    usort($name_relations, 'compare_name_relations_by_term_order_index');

    // compose
    $show_name_cache_only = FALSE;
    foreach ($name_relations as $name_rel) {

      $is_inverse_relation = $current_name_uuid == $name_rel->toName->uuid;
      $rel_footnote_key_markup = render_footnote_key(handle_name_relationship_as_footnote($name_rel),'');
      $relationship_markup = name_relationship_markup($current_name_uuid, $name_rel, $current_taxon_uuid, $show_name_cache_only);
      $label = cdm_relationship_type_term_abbreviated_label($name_rel->type, $is_inverse_relation);

      $symbol = cdm_relationship_type_term_symbol($name_rel->type, $is_inverse_relation);
      $symbol_markup = '<span class="symbol" title="' . $label . '">' . $symbol . '</span>' . $rel_footnote_key_markup . ' ';
      $relationship_markup = $symbol_markup . $relationship_markup;
      if ($relationship_markup) {
        $render_array['list']['items'][] = markup_to_render_array($relationship_markup,
          null,
          $item_prefix,
          $item_suffix);
      }
    }

    // name relationships to be displayed as non nec
    if (count($non_nec_name_rels) > 0) {
      $non_nec_markup = '';
      $show_name_cache_only = FALSE;
      foreach ($non_nec_name_rels as $name_rel) {

        $is_inverse_relation = $current_name_uuid == $name_rel->toName->uuid;
        $rel_footnote_key_markup = render_footnote_key(handle_name_relationship_as_footnote($name_rel),'');
        $relationship_markup = name_relationship_markup($current_name_uuid, $name_rel, $current_taxon_uuid, $show_name_cache_only);
        $label = cdm_relationship_type_term_abbreviated_label($name_rel->type, $is_inverse_relation);

        $symbol = $non_nec_markup ? ' nec ' : 'non';
        $symbol_markup = '<span class="symbol" title="' . $label . '">' . $symbol . '</span>' . $rel_footnote_key_markup .  ' ';
        $non_nec_markup .= $symbol_markup . $relationship_markup;
      }
      if ($non_nec_markup) {
        $render_array['list']['items'][] = markup_to_render_array($non_nec_markup,
          null,
          $item_prefix,
          $item_suffix);
      }
    }

    // orthographic variants

    if (count($orthographic_variants) > 0) {
      $show_name_cache_only = TRUE;

      foreach ($orthographic_variants as $name_rel) {

        $is_inverse_relation = $current_name_uuid == $name_rel->toName->uuid;
        $rel_footnote_key_markup = render_footnote_key(handle_name_relationship_as_footnote($name_rel),'');
        $relationship_markup = name_relationship_markup($current_name_uuid, $name_rel, $current_taxon_uuid, $show_name_cache_only);
        $label = cdm_relationship_type_term_abbreviated_label($name_rel->type, $is_inverse_relation);
        $symbol = cdm_relationship_type_term_symbol($name_rel->type, $is_inverse_relation);
        $symbol_markup = '<span class="symbol" title="' . $label . '">' . $symbol . '</span>' . $rel_footnote_key_markup .  ' ';

        $relationship_markup = $symbol_markup . $relationship_markup;

          if (isset($relationship_markup) && $relationship_markup) {
              $render_array['list']['items'][] = markup_to_render_array($relationship_markup,
                  null,
                  $item_prefix,
                  $item_suffix);
          }
      }

    }
  }
  return $render_array;
}

/**
 * @param $name_relations
 * @param $name_rel_type_filter
 *   Associative array with two keys:
 *   - 'direct': the relationship type uuids for the direct direction of the relation edge to be included
 *   - 'inverse': the relationship type uuids for the direct direction of the relation edge to be included
 * @param $current_name_uuid
 * @param $current_taxon_uuid
 * @param $list_prefix
 * @param $list_suffix
 * @param $item_prefix
 * @param $item_suffix
 * @return array
 *
 * @ingroup Compose
 */
function compose_new_name_relationships($name_relations, $name_rel_type_filter, $current_taxon_uuid, $name_type,
                                    $list_prefix, $list_suffix, $item_prefix, $item_suffix)
{
    $non_nec_name_reltype_uuids = array(UUID_NAMERELATIONSHIPTYPE_LATER_HOMONYM,
        UUID_NAMERELATIONSHIPTYPE_TREATED_AS_LATER_HOMONYM,
        UUID_NAMERELATIONSHIPTYPE_CONSERVED_AGAINST,
        UUID_NAMERELATIONSHIPTYPE_MISSPELLING,
        UUID_NAMERELATIONSHIPTYPE_BLOCKING_NAME_FOR,
        UUID_NAMERELATIONSHIPTYPE_AVOIDS_HOMONYM_OF,
        UUID_NAMERELATIONSHIPTYPE_IS_NOT);

    $render_array = array(
        'list' => array(
            '#prefix' => $list_prefix,
            '#suffix' => $list_suffix,
            'items' => array()
        ),
        'footnotes' => array()
    );

    // sources of name relationships are rendered as footnotes of the homotypic group, not in the bibliography,
    // see name_relationship_annotations_and_source_config(). The previous config is restored at the end.
    $last_annotations_and_source_config = RenderHints::getAnnotationsAndSourceConfig();

    if ($name_relations) {

        // remove all relations which are not selected in the settings and
        // separate all LATER_HOMONYM, TREATED_AS_LATER_HOMONYM, BLOCKING_NAME_FOR relations and ORTHOGRAPHIC_VARIANTs
        // for special handling
        $filtered_name_rels = array();
        $non_nec_name_rels = array();
        $orthographic_variants = array();
        foreach ($name_relations as $name_rel) {
            $rel_type_uuid = $name_rel->relTypeUuid;
            $is_inverse_relation = $name_rel->inverse;
            if ((!$is_inverse_relation && isset($name_rel_type_filter['direct'][$rel_type_uuid]) && $name_rel_type_filter['direct'][$rel_type_uuid])
                ||($is_inverse_relation && isset($name_rel_type_filter['inverse'][$rel_type_uuid]) && $name_rel_type_filter['inverse'][$rel_type_uuid])) {


                if ( array_search($rel_type_uuid, $non_nec_name_reltype_uuids) !== false &&
                    ((!$is_inverse_relation && $rel_type_uuid != UUID_NAMERELATIONSHIPTYPE_BLOCKING_NAME_FOR)
                        || ($is_inverse_relation && $rel_type_uuid == UUID_NAMERELATIONSHIPTYPE_BLOCKING_NAME_FOR))) {
                    $non_nec_name_rels[] = $name_rel;
                } else if (UUID_NAMERELATIONSHIPTYPE_ORTHOGRAPHIC_VARIANT == $rel_type_uuid) {
                    $orthographic_variants[] = $name_rel;
                } else {

                    $filtered_name_rels[] = $name_rel;
                }
            }
        }
        // group relations of the same type together (stable, keeps the order of first occurrence)
        // so that the type label needs to be shown only once per group
        $grouped_name_rels = array();
        foreach ($filtered_name_rels as $name_rel) {
            $grouped_name_rels[$name_rel->relType][] = $name_rel;
        }
        $name_relations = array();
        foreach ($grouped_name_rels as $rels_of_type) {
            $name_relations = array_merge($name_relations, $rels_of_type);
        }

        //usort($name_relations, 'compare_name_relations_by_term_order_index');

        // compose
        $show_name_cache_only = FALSE;
        $is_first = TRUE;
        $previous_rel_type = NULL;
        $count = count($name_relations);
        foreach ($name_relations as $name_rel) {

            //$is_inverse_relation = $name_rel->inverse;
            $rel_type_uuid = $name_rel->relTypeUuid;
            $rel_footnote_key_markup = render_footnote_key(handle_name_relationship_as_footnote($name_rel),'');
            if ((($rel_type_uuid === UUID_NAMERELATIONSHIPTYPE_LATER_HOMONYM && !variable_get(CDM_SHOW_COMPLETE_NAME_FOR_HOMONYM, TRUE)) || ($rel_type_uuid === UUID_NAMERELATIONSHIPTYPE_LATER_ISONYM && !variable_get(CDM_SHOW_COMPLETE_NAME_FOR_ISONYM, TRUE)))) {
              $genus_tag= $name_rel->nameLabel[0];
              if ($genus_tag->type != 'name'){
                $genus_tag= $name_rel->nameLabel[1];
              }
              $genus_tag->text = substr($genus_tag->text, 0,1).'.';
            }
            $relationship_markup = name_relationship_new_markup( $name_rel, $current_taxon_uuid, $name_rel->relType, $show_name_cache_only);
            $label = $name_rel->relType;

            $symbol = $name_rel->relType;
            if ($previous_rel_type !== NULL && $previous_rel_type === $name_rel->relType) {
                // same type as the preceding relation: omit the repeated type label
                $symbol_markup = $rel_footnote_key_markup ? $rel_footnote_key_markup . ' ' : '';
            } else {
                $symbol_markup = '<span class="symbol" title="' . $label . '">' . $symbol . '</span>' . $rel_footnote_key_markup . ' ';
            }
          RenderHints::setAnnotationsAndSourceConfig(name_relationship_annotations_and_source_config());
          $annotations_and_sources = handle_new_annotations_and_sources($name_rel);
            $previous_rel_type = $name_rel->relType;
            $separator = '';
            if (!$is_first){
                if ($count == 1){
                  $separator = ' and ';
                }else{
                  $separator = ', ';
                }

            }
            $relationship_markup = $separator . $symbol_markup . $relationship_markup . $annotations_and_sources->footNoteKeysMarkup();
            if ($relationship_markup) {
                $render_array['list']['items'][] = markup_to_render_array($relationship_markup,
                    null,
                    $item_prefix,
                    trim($item_suffix));
            }
            $is_first = FALSE;
            $count--;
        }

        // name relationships to be displayed as non nec
        if (count($non_nec_name_rels) > 0) {
            $non_nec_markup = '';
            $show_name_cache_only = FALSE;
            $count = count($non_nec_name_rels);
            foreach ($non_nec_name_rels as $name_rel) {
                RenderHints::setAnnotationsAndSourceConfig(name_relationship_annotations_and_source_config());
                $annotations_and_sources = handle_new_annotations_and_sources($name_rel);
                $is_inverse_relation = $name_rel->inverse;
                $rel_footnote_key_markup = render_footnote_key(handle_name_relationship_as_footnote($name_rel),'');
                if ((($name_rel->relTypeUuid === UUID_NAMERELATIONSHIPTYPE_LATER_HOMONYM && !variable_get(CDM_SHOW_COMPLETE_NAME_FOR_HOMONYM, TRUE)) || ($rel_type_uuid === UUID_NAMERELATIONSHIPTYPE_LATER_ISONYM && !variable_get(CDM_SHOW_COMPLETE_NAME_FOR_ISONYM, TRUE)))) {
                   $genus_tag= $name_rel->nameLabel[0];
                   if ($genus_tag->type != 'name'){
                     $genus_tag= $name_rel->nameLabel[1];
                   }
                  $genus_tag->text = substr($genus_tag->text, 0,1).'.';
                }
                $relationship_markup = name_relationship_new_markup($name_rel, $current_taxon_uuid, $name_type, $show_name_cache_only);
                $label = $name_rel->relType;

                $symbol = $non_nec_markup ? ' nec ' : 'non';

                $symbol_markup = '<span class="symbol" title="' . $label . '">' . $symbol . '</span>' . $rel_footnote_key_markup .  ' ';
                $non_nec_markup .= $symbol_markup . $relationship_markup;
                $non_nec_markup .= $annotations_and_sources->footNoteKeysMarkup();
            }
            if ($non_nec_markup) {
                $render_array['list']['items'][] = markup_to_render_array($non_nec_markup,
                    null,
                    $item_prefix,
                    trim($item_suffix));
            }
        }

        // orthographic variants
        if (count($orthographic_variants) > 0) {
            $show_name_cache_only = TRUE;
            $is_first = TRUE;
            foreach ($orthographic_variants as $name_rel) {
                RenderHints::setAnnotationsAndSourceConfig(name_relationship_annotations_and_source_config());

                //$is_inverse_relation = $current_name_uuid == $name_rel->nameUuid;
                $fnKeys = array();
                $fnKeys[] = handle_name_relationship_as_footnote($name_rel);

                $annotations_and_sources =  handle_new_only_sources($name_rel);

                $fnKeys = array_merge($annotations_and_sources->getFootNoteKeys(), $fnKeys);
                usort($fnKeys, function($a, $b) {
                    if ($a == $b) return 0;
                    if ($a == null) return -1;
                    if ($b == null) return 1;
                    if (is_numeric($a->keyStr) && is_numeric($b->keyStr)){
                        return $a->keyStr - $b->keyStr;
                    }else if (is_numeric($b->keyStr) && !is_numeric($a->keyStr)){
                        return -1;
                    }else if (is_numeric($a->keyStr) && !is_numeric($b->keyStr)){
                        return 1;
                    }
                    return strlen($a->keyStr) - strlen($b->keyStr) ?: strcmp($a->keyStr, $b->keyStr);});
                $rel_footnote_key_markup = render_footnote_keys($fnKeys, ',');
               // $rel_footnote_key_markup .= render_footnote_key($fnKeys[1]);

                $relationship_markup = name_relationship_new_markup( $name_rel, $current_taxon_uuid, $name_type, true);
                $label = $name_rel->relType;
                $symbol = $name_rel->relType;
                $symbol_markup = '<span class="symbol" title="' . $label . '">' . $symbol . '</span>' . $rel_footnote_key_markup .  ' ';
                $annotations_and_sources = handle_new_only_annotations($name_rel);
                $separator = '';
                if (!$is_first || count($non_nec_name_rels) > 0 || count($name_relations)>0){
                    $separator = ', ';
                }
                $relationship_markup = $separator . $symbol_markup . $relationship_markup;

                $relationship_markup .= $annotations_and_sources->footNoteKeysMarkup();
                if (isset($relationship_markup) && $relationship_markup) {
                    $render_array['list']['items'][] = markup_to_render_array($relationship_markup,
                        null,
                        $item_prefix,
                        trim($item_suffix));
                }
            }

        }
    }
    RenderHints::setAnnotationsAndSourceConfig($last_annotations_and_source_config);
    return $render_array;
}

/**
 * @param $taxon
 * @return array
 */
function cdm_name_relationships_for_taxon($taxon)
{
  $from_name_relations = cdm_ws_get(CDM_WS_PORTAL_TAXON_FROM_NAMERELATIONS, $taxon->uuid);
  $to_name_relations = cdm_ws_get(CDM_WS_PORTAL_TAXON_TO_NAMERELATIONS, $taxon->uuid);
  $name_relations = array_merge($from_name_relations, $to_name_relations);
  return $name_relations;
}

function cdm_name_relationships_for_taxon_new($taxon_dto)
{
    //TODO: without WS calls
    /*$from_name_relations = cdm_ws_get(CDM_WS_PORTAL_TAXON_FROM_NAMERELATIONS, $taxon_dto->uuid);
    $to_name_relations = cdm_ws_get(CDM_WS_PORTAL_TAXON_TO_NAMERELATIONS, $taxon_dto->uuid);
    $name_relations = array_merge($from_name_relations, $to_name_relations);*/
    $name_relations = array();
    if (isset_not_empty($taxon_dto->relatedNames) && isset_not_empty($taxon_dto->relatedNames->items)){
        $name_relations = $taxon_dto->relatedNames->items;
    }
    return $name_relations;
}

/**
 * Recursively searches the array for the $key and sets the given value.
 *
 * Expects the key to be used only once in nested array structures.
 *
 * @param mixed $key
 *   Key to search for.
 * @param mixed $value
 *   Value to set.'
 * @param array $array
 *   Array to search in.
 *
 * @return array
 *   The array the key has been found.
 */
function &array_setr($key, $value, array &$array) {
  $res = NULL;
  foreach ($array as $k => &$v) {
    if ($key == $k) {
      $v = $value;
      return $array;
    }
    elseif (is_array($v)) {
      $innerArray = array_setr($key, $value, $v);
      if ($innerArray) {
        return $array;
      }
    }
  }
  return $res;
}

/**
 * Recursively searches the array for the $key and sets is to $new_key
 *
 * Expects the key to be used only once in nested array structures.
 *
 * @param mixed $key
 *   Key to search for.
 * @param mixed $new_key
 *   The new key to use
 * @param array $array
 *   Array to search in.
 *
 * @return bool
 *   True if the key has been found.
 */
function array_replace_keyr($key, $new_key, array &$array) {
  $res = NULL;
  if(array_key_exists($key, $array)){
    $value = $array[$key];
    unset($array[$key]);
    $array[$new_key] = $value;
    return true;
  } else {
    // search in next level
    foreach ($array as &$v) {
        if (is_array($v)) {
          array_replace_keyr($key, $new_key, $v);
        }
      }
  }

  return false;
}

/**
 * @todo Please document this function.
 * @see http://drupal.org/node/1354
 */
function &get_preceding_contentElement($contentElementKey, array &$renderTemplate) {
  $res = NULL;
  $precedingElement = NULL;
  foreach ($renderTemplate as &$part) {
    foreach ($part as $key => &$element) {
      if ($key == $contentElementKey) {
        return $precedingElement;
      }
      $precedingElement = $element;
    }
  }
  return $res;
}

/**
 * @todo Please document this function.
 * @see http://drupal.org/node/1354
 */
function &get_preceding_contentElementKey($contentElementKey, array &$renderTemplate) {
  $res = NULL;
  $precedingKey = NULL;
  foreach ($renderTemplate as &$part) {
    if (is_array($part)) {
      foreach ($part as $key => &$element) {
        if ($key == $contentElementKey) {
          return $precedingKey;
        }
        if (!str_beginsWith($key, '#')) {
          $precedingKey = $key;
        }
      }
    }
  }
  return $res;
}

function nameTypeToDTYPE($dtype){

  static $nameTypeLabelMap = array(
    "ICNB" => "BacterialName",
    "ICNAFP" => "BotanicalName",
    "ICNCP" => "CultivarPlantName",
    "ICZN" => "ZoologicalName",
    "ICVCN" => "ViralName",
    "Any taxon name" => "TaxonName",
    "NonViral" => "TaxonName",
    "Fungus" => "BotanicalName",
    "Plant" => "BotanicalName",
    "Algae" => "BotanicalName",
  );
  if(array_key_exists($dtype, $nameTypeLabelMap)){
      return $nameTypeLabelMap[$dtype];
  }
  return '';


}


function compare_name_relations_by_term_order_index($name_rel1, $name_rel2){
  return compare_terms_by_order_index($name_rel1->type, $name_rel2->type);
}

/**
 * Provides an array with the different registration types covered by the passed registration.
 *
 * The labels in the returned array are translatable.
 *
 * See also https://dev.e-taxonomy.eu/redmine/issues/8016
 *
 * @param $registration_dto
 * @return array
 *    An array of the labels describing the different registration types covered by the passed registration.
 */
function registration_types($registration_dto){
  $reg_type_labels = array();
  if(isset($registration_dto->nameRef)){
    $reg_type_labels["name"] = t("new name");
    $reg_type_labels["taxon"] = t("new taxon");
    $name_relations = cdm_ws_fetch_all(str_replace("$0", $registration_dto->nameRef->uuid, CDM_WS_PORTAL_NAME_NAME_RELATIONS));
    $is_new_combination = true;
    foreach($name_relations as $name_rel){
      if(isset($name_rel->type->uuid)){
        $name_is_from_name = $registration_dto->nameRef->uuid == $name_rel->fromName->uuid;
        switch($name_rel->type->uuid) {
          case UUID_NAMERELATIONSHIPTYPE_BASIONYM:
            if(!$name_is_from_name){
              $reg_type_labels["basionym"] = t("new combination");
              $is_new_combination = true;
            }
            break;
          case UUID_NAMERELATIONSHIPTYPE_REPLACED_SYNONYM:
            if(!$name_is_from_name) {
              $is_new_combination = true;
            }
            break;
          case UUID_NAMERELATIONSHIPTYPE_VALIDATED_BY_NAME:
            if(!$name_is_from_name) {
              $reg_type_labels["validation"] = t("validation");
            }
            break;
          case UUID_NAMERELATIONSHIPTYPE_ORTHOGRAPHIC_VARIANT:
            if(!$name_is_from_name) {
              $reg_type_labels["orth_var"] = t("orthographical correction");
            }break;
          default:
            // NOTHING
        }
      }
    }
    if($is_new_combination){
      unset($reg_type_labels["taxon"]);
    }
  }
  if(isset($registration_dto->orderedTypeDesignationSets)){
    $reg_type_labels[] = t("new nomenclatural type");
  }
  return $reg_type_labels;
}

/**
 * Collects and deduplicates the type designations associated with the passes synonyms.
 *
 * @param $synonymy_group
 *    An array containing a homotypic or heterotypic group of names.
 * @param $accepted_taxon_name_uuid
 *    The uuid of the accepted taxon name. Optional parameter which is required when composing
 *    the information for the homotypic group. In this case the accepted taxon is not included
 *    in the $synonymy_group and must therefor passed in this second parameter.
 *
 * @return array
 *    The CDM TypeDesignation entities
 */
function type_designations_for_synonymy_group($synonymy_group, $accepted_taxon_name_uuid = null)
{
  if (count($synonymy_group) > 0) {
    $name_uuid = array_pop($synonymy_group)->name->uuid;
  } else {
    $name_uuid = $accepted_taxon_name_uuid;
  }
  if ($name_uuid) {
   $type_designations = cdm_ws_get(CDM_WS_PORTAL_NAME_TYPEDESIGNATIONS_IN_HOMOTYPICAL_GROUP, $name_uuid);
    if ($type_designations) {
      return $type_designations;
    }
  }

  return array();
}

/**
 * Collects and deduplicates the type designations associated with the passes synonyms.
 *
 * @param $synonymy_group
 *    An array containing a homotypic or heterotypic group of names.
 * @param $accepted_taxon_name_uuid
 *    The uuid of the accepted taxon name. Optional parameter which is required when composing
 *    the information for the homotypic group. In this case the accepted taxon is not included
 *    in the $synonymy_group and must therefor passed in this second parameter.
 *
 * @return array
 *    The CDM TypeDesignation entities
 */
function new_type_designations_for_synonymy_group($synonymy_group, $accepted_taxon_name_uuid = null)
{
    if (count($synonymy_group) > 0) {
        $name_uuid = array_pop($synonymy_group)->name->uuid;
    } else {
        $name_uuid = $accepted_taxon_name_uuid;
    }
    if ($name_uuid) {
        $type_designations = cdm_ws_get(CDM_WS_PORTAL_NAME_TYPEDESIGNATIONS_IN_HOMOTYPICAL_GROUP, $name_uuid);
        if ($type_designations) {
            return $type_designations;
        }
    }

    return array();
}
/**
 * Compares two SpecimenTypeDesignations
 *
 * @param object $a
 *   A SpecimenTypeDesignation.
 * @param object $b
 *   SpecimenTypeDesignation.
 */
function compare_specimen_type_designation($a, $b) {

  $cmp_by_status = compare_type_designations_by_status($a,$b);
  if($cmp_by_status !== 0){
    return $cmp_by_status;
  }

  $aQuantifier = FALSE;
  $bQuantifier = FALSE;
  if ($aQuantifier == $bQuantifier) {
    // Sort alphabetically.
    $a_text =  isset($a->typeSpecimen->titleCache) ? preg_replace('/[\[\]\"]/', '', $a->typeSpecimen->titleCache) : '';
    $b_text =  isset($b->typeSpecimen->titleCache) ? preg_replace('/[\[\]\"]/', '', $b->typeSpecimen->titleCache) : '';
    return strcasecmp($a_text, $b_text);
  }
  return ($aQuantifier < $bQuantifier) ? -1 : (($aQuantifier > $bQuantifier) ? 1 : 0);
}

/**
 * Compares the status of two TypeDesignations
 *
 * @param object $a
 *   A TypeDesignation
 * @param object $b
 *   TypeDesignation
 */
function compare_type_designations_by_status($a, $b) {
  $status_a = isset($a->typeStatus) ? $a->typeStatus : null;
  $status_b = isset($b->typeStatus) ? $b->typeStatus : null;
  return compare_type_designation_status($status_a, $status_b);
}

/**
 * Compares two TypeDesignationStatusBase
 *
 * @param object $a
 *   A TypeDesignationStatusBase.
 * @param object $b
 *   TypeDesignationStatusBase.
 */
function compare_type_designation_status($a, $b) {
  $type_status_order = type_status_order();
  $aQuantifier = FALSE;
  $bQuantifier = FALSE;
  if (isset($a->label) && isset($b->label)) {
    $aQuantifier = array_search($a->label, $type_status_order);
    $bQuantifier = array_search($b->label, $type_status_order);
  }
  return ($aQuantifier < $bQuantifier) ? -1 : (($aQuantifier > $bQuantifier) ? 1 : 0);
}

/**
 * Compares the two TextualTypeDesignations
 *
 * @param object $a
 *   A TextualTypeDesignations.
 * @param object $b
 *   TextualTypeDesignations.
 */
function compare_textual_type_designation($a, $b) {

  $cmp_by_status = compare_type_designations_by_status($a,$b);
  if($cmp_by_status !== 0){
    return $cmp_by_status;
  }

  $aQuantifier = FALSE;
  $bQuantifier = FALSE;
  if ($aQuantifier == $bQuantifier) {
    // Sort alphabetically.
    $a_text =  isset($a->text_L10n->text) ? $a->text_L10n->text : '';
    $b_text =  isset($b->text_L10n->text) ? $b->text_L10n->text : '';
    return strcasecmp($a_text, $b_text);
  }
  return ($aQuantifier < $bQuantifier) ? -1 : (($aQuantifier > $bQuantifier) ? 1 : 0);
}


/**
 * Compares two SpecimenTypeDesignation status labels
 *
 * @param string $a
 *   A TypeDesignationStatus label.
 * @param string $b
 *   A TypeDesignationStatus label.
 */
function compare_type_designation_status_labels($a, $b) {

  $type_status_order = type_status_order();

  $aQuantifier = FALSE;
  $bQuantifier = FALSE;
  if (isset($a) && isset($b)) {
    $aQuantifier = array_search(ucfirst($a), $type_status_order);
    $bQuantifier = array_search(ucfirst($b), $type_status_order);
  }
  return ($aQuantifier < $bQuantifier) ? -1 : 1;
}

/**
 * Preliminary implementation of a preset to define a sort order for
 * type designation status.
 *
 * TODO this is only preliminary and may break in future,
 *      see https://dev.e-taxonomy.eu/redmine/issues/8402?issue_count=96&issue_position=4&next_issue_id=8351&prev_issue_id=7966#note-4
 * @return array
 *   The array of orderd type labels
 */
function type_status_order()
{
  /*
    This is the desired sort order as of now: Holotype Isotype Lectotype
    Isolectotype Syntype.
    TODO Basically, what we are trying to do is, we define
    an ordered array of TypeDesignation-states and use the index of this array
    for comparison. This array has to be filled with the cdm- TypeDesignation
    states and the order should be parameterisable inside the dataportal.
    */
  static $type_status_order = array(
    'Epitype',
    'Holotype',
    'Isotype',
    'Lectotype',
    'Isolectotype',
    'Syntype',
    'Paratype'
  );
  return $type_status_order;
}

/**
 * Return HTML for the lectotype citation with the correct layout.
 *
 * This function prints the lectotype citation with the correct layout.
 * Lectotypes are renderized in the synonymy tab of a taxon if they exist.
 *
 * @param mixed $typeDesignation
 *   Object containing the lectotype citation to print.
 *
 * @return string
 *   Valid html string.
 */
function type_designation_citation_layout($typeDesignation, $footnote_separator = ',') {
  $res = '';
  $citation = $typeDesignation->designationSource->citation;
  $pages = $typeDesignation->designationSource->citationMicroReference;
  if(isset($typeDesignation->typeStatus->uuid) && isset($typeDesignation->typeStatus->representation_L10n)) {
    if ( $typeDesignation->typeStatus->uuid == UUID_NTD_ORIGINAL_DESIGNATION || $typeDesignation->typeStatus->uuid == UUID_NTD_MONOTYPY) {
      $res = ' (' . $typeDesignation->typeStatus->representation_L10n . ')';
      return $res;
    }
  }

  if ($citation) {
    // $type = $typeDesignation_citation->type;
    $year = isset($citation->datePublished->start) ? substr($citation->datePublished->start, 0, 4) : '';
    $author = isset($citation->authorship->titleCache) ? $citation->authorship->titleCache : '';
    $res .= ' (designated by ';
    $res .= $author;
    $res .= ($year ? ' ' . $year : '');
    $res .= ($pages ? ': ' . $pages : '');
    // $res .= ')';

    // footnotes should be rendered in the parent element so we
    // are relying on the FootnoteListKey set there
    $fkey_typeDesignation = FootnoteManager::addNewFootnote(RenderHints::getFootnoteListKey(), $citation->titleCache);
    $res .= render_footnote_key($fkey_typeDesignation, $footnote_separator,TRUE) . ')';
  }
  return $res;
}

/**
 * Creates markup for the status of a type designation. In case the status or its representation is missing the label will be set to "Type"
 *
 * @param $type_designation
 * @return string
 */
function type_designation_status_label_markup($type_designation)
{
  return '<span class="type-status">'
    . ((isset($type_designation->typeStatus->representation_L10n)) ? ucfirst($type_designation->typeStatus->representation_L10n) : t('Type')) . '</span>'
    ;
}

/**
 * Creates markup for the status of a type designation DTO.
 * In case the status or its representation is missing the label will be set to "Type"
 *
 * @param $type_designation
 * @return string
 */
function type_designation_dto_status_label_markup($type_designation)
{
  return '<span class="type-status">'
    . ((isset($type_designation->typeStatus_L10n)) ? ucfirst($type_designation->typeStatus_L10n) : t('Type')) . '</span>'
    ;
}
/**
 * TODO: This needs to be adapted to the new DTO implementation
 * Renders the homotypic synonymy group for the accepted taxon in the synonymy.
 *
 * Foonotes of the accepted taxon will also be rendered here in the
 * homotypic synonymy group even if the synonymList or prependedSynonyms are
 * empty. Therefore  the homotypic group and accepted taxon share the  same
 * footnote key.
 *
 * @param $variables
 *   an associative array:
 *   - synonymList: the list of cdm Synonym entities
 *   - accepted_taxon_uuid: the uuid of the accepted taxon
 *   - prependedSynonyms: further synonyms which should be prepended
 *      before the actual list of synonyms
 *
 * @return string the markup
 * @throws \Exception
 */
function cdm_new_homotypicSynonymyGroup($variables) {
    $synonymGroup= $variables['synonyms'];
    $synonymList = $synonymGroup -> synonyms -> items;
    $syn_secs = null;
    if (isset_not_empty($synonymGroup->taggedSynSecs) ){
      $syn_secs = $synonymGroup->taggedSynSecs;
    }
    $accepted_taxon_name_uuid = $variables['accepted_taxon_name_uuid'];
    //$prependedSynonyms = $variables['prependedSynonyms'];

    RenderHints::pushToRenderStack('homotypicSynonymyGroup');

    $type_designations_in_group = NULL;

    $out = '<div class="homotypic-synonymy-group">';

    //$type_designations = type_designations_for_synonymy_group($synonymList, $accepted_taxon_name_uuid);
    $type_designations = $synonymGroup -> taggedTypes;
    $homotypic_synonym_group_end = '';
    if ((isset($type_designations) && count($type_designations) > 0)|| is_array($synonymList)) {
        $out .= '<ul class="homotypicSynonyms">';
        $homotypic_synonym_group_end = '</ul>';
        //if (!empty($prependedSynonyms)) {
        //  foreach ($prependedSynonyms as $taxon) {
        //    $out .= '<li class="synonym">' . cdm_related_taxon($taxon, UUID_HOMOTYPIC_SYNONYM_OF) . '</li>';
        //  }
        //}

        if (isset($synonymList[0])) {
            foreach ($synonymList as $synonym) {
                $out .= '<li class="synonym">' . cdm_new_related_taxon($synonym, UUID_HOMOTYPIC_SYNONYM_OF) . '</li>';
            }
        }
        $footnote_markup = '';
        if (isset($type_designations) && count($type_designations) > 0) {
            $out .= '<ul class="typeDesignations">';
            $annotations_and_sources = new AnnotationsAndSources();
            $out .=  cdm_tagged_text_with_ref_footnote_to_markup($type_designations, array(), 'span', $annotations_and_sources);

            /*$ref_tagged_text = tagged_text_extract($type_designations, 'reference');
            if ($ref_tagged_text){
                $footnote_markup .= '<span class="reference">' . $ref_tagged_text[0]->entityReference->label . '</span>';
            }*/
            //if (isset($secref_tagged_text[1]->entityReference) ){//&& isset($taxon_base->secSource->citationMicroReference)) {
            //    $footnote_markup .= (isset_not_empty($taxon_base->secSource->citationMicroReference) ? ': <span class="reference_detail">' . $taxon_base->secSource->citationMicroReference . '</span>' : '');
            //}
            /*if ($footnote_markup) {
                $foot_note_key_type_des = FootnoteManager::addNewFootnote(RenderHints::getFootnoteListKey(), $footnote_markup);
                if(isset($foot_note_key_type_des)){
                    // the nomenclatural status footnote key refers to the source citation
                    $annotations_and_sources->addFootNoteKey($foot_note_key_type_des);
                    $out .= $annotations_and_sources->footNoteKeysMarkup();
                }
            }*/
            $out .= '</ul>';
        }
      if ($syn_secs != null && count($syn_secs) > 0 && variable_get(CDM_SYNONYMY_SYN_SEC_PER_HOMOTYPIC_GROUP, 0) != 0) {
        $syn_sec_text = '<ul class="synSecSources"> syn. sec.: ';
        // $out .= '<ul class="synSecSources"> Syn. sec.: ';
        $syn_sec_text .= cdm_tagged_text_with_ref_footnote_to_markup($syn_secs);


        //TODO: this should not happen, but as long as the syn secs are empty sometimes we use this workaround
        if ($syn_sec_text != '<ul class="synSecSources"> Syn. sec.: '){
          $out .= $syn_sec_text;
        }

        //$out .=  cdm_tagged_text_to_markup($type_designations);
        //$out .= '</ul>';
      }

    }

    //$out .= '</ul>';
    $out .= $homotypic_synonym_group_end;

    // ------- footnotes ------- //

    // all foonotes of the homotypic group and also of the accepted taxon are
    // rendered here, both should have the same footnote key
    $out .= '<ul class="footnotes">';
    $out .= render_footnotes(RenderHints::getFootnoteListKey(), 'li');
    $out .= '</ul>';

    $out .= '</div>';


    RenderHints::popFromRenderStack();
    return $out;
}
/**
 * @todo Please document this function.
 * @see http://drupal.org/node/1354
 */
function cdm_new_heterotypicSynonymyGroup($variables) {
    $synonymGroup= $variables['homotypicalGroup'];
    $synonymList = $synonymGroup -> synonyms;
    //$homotypical_group = $variables['homotypicalGroup'];
    RenderHints::pushToRenderStack('heterotypicSynonymyGroup');
  $annotations_and_sources = new AnnotationsAndSources();
    $out = '';

    $out = '<div class="heterotypic-synonymy-group"><ul class="heterotypicSynonymyGroup">';

    $footnoteListKey = (isset($synonymGroup->synonyms->items[0]) ? $synonymGroup->synonyms->items[0]->uuid : 'NULL');
    RenderHints::setFootnoteListKey($footnoteListKey);

    // $type_designations= new_type_designations_for_synonymy_group($synonymGroup);
    $type_designations = $synonymGroup->taggedTypes;
    $syn_secs = null;
    if (isset_not_empty($synonymGroup->taggedSynSecs) ){
      $syn_secs = $synonymGroup->taggedSynSecs;
    }

    $is_first_entry = TRUE;
    foreach ($synonymList->items as $synonym) {
        if ($is_first_entry) {
            $is_first_entry = FALSE;
            // Is first list entry.
            $out .= '<li class="firstentry synonym">' . cdm_new_related_taxon($synonym, UUID_HETEROTYPIC_SYNONYM_OF) . '</li>';
        }
        else {
            $out .= '<li class="synonym">' . cdm_new_related_taxon($synonym, UUID_HOMOTYPIC_SYNONYM_OF) . '</li>';
        }
    }

    if (isset($type_designations) && count($type_designations) > 0) {
        $out .= '<ul class="typeDesignations">';
        $out .=  cdm_tagged_text_with_ref_footnote_to_markup($type_designations);
        //$out .=  cdm_tagged_text_to_markup($type_designations);
        $out .= '</ul>';
    }


  if ($syn_secs != null && count($syn_secs) > 0 && variable_get(CDM_SYNONYMY_SYN_SEC_PER_HOMOTYPIC_GROUP, 0) != 0) {
    $syn_sec_text = '<ul class="synSecSources"> Syn. sec.: ';
   // $out .= '<ul class="synSecSources"> Syn. sec.: ';
    $syn_sec_text .= cdm_tagged_text_with_ref_footnote_to_markup($syn_secs);


    //TODO: this should not happen, but as long as the syn secs are empty sometimes we use this workaround
    if ($syn_sec_text != '<ul class="synSecSources"> Syn. sec.: '){
      $out .= $syn_sec_text;
    }

    //$out .=  cdm_tagged_text_to_markup($type_designations);
    //$out .= '</ul>';
  }

    $out .= '</ul>';

    // ------- footnotes ------- //
    $out .= '<ul class="footnotes">';
    $out .= render_footnotes(RenderHints::getFootnoteListKey(), 'li');
    $out .= '</ul>';

    $out .= '</div>';

    RenderHints::popFromRenderStack();

    return $out;
}
